/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file Tasks.cpp

File Description:
##  Thread of the task, its progress bar and its output
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/controls.hpp"
#include "xdump/ui/gui/Tasks.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QVBoxLayout>
#include <exception>
#include <utility>

constexpr int POLL_MILLISECONDS = 100;
constexpr int LOG_LINES = 5000;

xdump::gui::Tasks::Tasks(const x::design::Texts& texts, QWidget* parent)
: QWidget(parent), _texts{texts}
{
    QVBoxLayout* layout = new QVBoxLayout(this);

    this->_log = new QPlainTextEdit(this);
    this->_log->setReadOnly(true);
    this->_log->setMaximumBlockCount(LOG_LINES);
    this->_log->setFont(QFont(x::ui::monospace_family()));
    this->_log->setAccessibleName(x::ui::translate(texts, "log"));
    this->_log->setPlaceholderText(x::ui::translate(texts, "log"));
    this->_bar = new QProgressBar(this);
    this->_bar->setRange(0, 0); // the length of a step is not known
    this->_bar->setVisible(false);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(this->_bar);
    layout->addWidget(this->_log);
    this->_timer.setInterval(POLL_MILLISECONDS);
    QObject::connect(&this->_timer, &QTimer::timeout, this, [this]() {this->poll_();});
}

void xdump::gui::Tasks::start(x::app::JobWork work, std::function<void(void)> done)
{
    if (this->_job) return;

    x::app::JobWork guarded = [this, work = std::move(work)](x::app::JobControl& control) {
        try {
            work(control);
        } catch (const utils::exception::IException& e) {
            const std::lock_guard lock(this->_lock);
            this->_error = e.info(); // the message of the job only tells the family of the error
            throw;
        }
    };

    this->_error.clear();
    this->_done = std::move(done);
    this->_job = std::make_unique<x::app::Job>("task", std::move(guarded));
    this->_bar->setVisible(true);
    this->tell_(true);
    this->_job->start();
    this->_timer.start();
}

void xdump::gui::Tasks::append(std::string_view line)
{
    const std::lock_guard lock(this->_lock);

    this->_lines.emplace_back(line);
}

void xdump::gui::Tasks::guard(const std::function<void(void)>& action)
{
    try {
        action();
    } catch (const utils::exception::IException& e) {
        this->append(e.info());
        this->flush_();
        this->say(QString::fromUtf8(e.info()), x::ui::Tone::Danger);
    } catch (const std::exception& e) {
        this->append(e.what());
        this->flush_();
        this->say(QString::fromUtf8(e.what()), x::ui::Tone::Danger);
    }
}

void xdump::gui::Tasks::flush_(void)
{
    std::vector<std::string> lines;

    {
        const std::lock_guard lock(this->_lock);
        lines.swap(this->_lines);
    }
    for (const std::string& line: lines)
        this->_log->appendPlainText(QString::fromStdString(line));
}

void xdump::gui::Tasks::poll_(void)
{
    this->flush_();
    if (!this->_job) return;

    const x::app::JobStatus status = this->_job->status();

    if (status.state == x::app::JobState::Waiting || status.state == x::app::JobState::Running) return;

    const std::function<void(void)> done = std::move(this->_done);

    this->_timer.stop();
    (void)this->_job->wait();
    this->_job.reset();
    this->_bar->setVisible(false);
    this->flush_();
    this->tell_(false);
    if (status.state == x::app::JobState::Failed) {
        const QString error = QString::fromStdString(this->_error.empty() ? status.error : this->_error);
        this->_log->appendPlainText(error);
        this->say(x::ui::translate(this->_texts, "task.failed") + ": " + error, x::ui::Tone::Danger);
    } else if (done) {
        this->guard(done); // may start the next task
    }
}

void xdump::gui::Tasks::tell_(const bool busy)
{
    for (const std::function<void(bool)>& listener: this->_listeners)
        listener(busy);
}
