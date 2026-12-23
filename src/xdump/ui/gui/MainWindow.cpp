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
##  @file MainWindow.cpp

File Description:
##  Layout of the window, opening of a profile and switch of page
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/gui/MainWindow.hpp"
#include "x/ui/widgets/controls.hpp"
#include "x/ui/widgets/basics.hpp"
#include "xdump/ui/gui/texts.hpp"
#include <x/app/paths/Paths.hpp>
#include <x/design/colors.hpp>
#include <QFileDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QTimer>
#include <memory>

enum Page {Modules, Editor, Sync};

xdump::gui::MainWindow::MainWindow(xdump::host::IHost& host, xdump::workspace::Settings& settings, const std::filesystem::path& folder)
: _state{host, settings, x::app::Paths("xdump").state(),
    xdump::gui::make_texts(x::design::resolve_language(settings.option("language"))), nullptr}
{
    QWidget* central = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(central);
    QSplitter* split = new QSplitter(Qt::Vertical, central);
    const std::function<void(void)> changed = [this]() {this->refresh_();};

    this->_tasks = new xdump::gui::Tasks(this->_state.texts, split);
    this->_pages = new QStackedWidget(split);
    this->_modules = new xdump::gui::ModulesPage(this->_state, *this->_tasks, this->_pages);
    this->_editor = new xdump::gui::EditorPage(this->_state, *this->_tasks, changed, this->_pages);
    this->_sync = new xdump::gui::SyncPage(this->_state, *this->_tasks, changed, this->_pages);
    this->_pages->addWidget(this->_modules);
    this->_pages->addWidget(this->_editor);
    this->_pages->addWidget(this->_sync);
    split->addWidget(this->_pages);
    split->addWidget(this->_tasks);
    split->setStretchFactor(0, 3);
    split->setStretchFactor(1, 1);
    split->setChildrenCollapsible(false);
    layout->addWidget(this->header_());
    layout->addWidget(split, 1);
    this->setCentralWidget(central);
    this->setWindowTitle("xdump");
    this->resize(980, 720);
    // One task at a time: nothing else is started meanwhile
    this->_tasks->listen([this](const bool busy) {this->_pages->setEnabled(!busy);});

    // Once the window is shown, so its questions have it as parent
    QTimer::singleShot(0, this, [this, folder]() {
        if (folder.empty()) this->choose_();
        else this->open_(folder);
    });
}

QWidget* xdump::gui::MainWindow::header_(void)
{
    QWidget* header = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(header);
    const x::ui::Choices pages = {{"modules", this->_state.tr("page.modules")}, {"editor", this->_state.tr("page.editor")},
        {"sync", this->_state.tr("page.sync")}};
    QWidget* segments = x::ui::make_segmented(pages, "modules", [this](const QString& id) {
        this->show_(id == "editor" ? Page::Editor : id == "sync" ? Page::Sync : Page::Modules);
    });
    QPushButton* open = x::ui::make_button(this->_state.tr("profile.open"), x::ui::ButtonKind::Ghost);
    QWidget* theme = x::ui::make_theme_switch(this->_state.texts, [this](const x::design::Mode mode) {
        this->_tasks->guard([this, mode]() {this->_state.settings.setOption("theme", std::string(x::design::mode_name(mode)));});
    });
    QWidget* language = x::ui::make_language_switch(this->_state.texts, [this](const x::design::Language chosen) {
        this->_tasks->guard([this, chosen]() {
            this->_state.settings.setOption("language", std::string(x::design::language_code(chosen)));
            this->_tasks->say(this->_state.tr("restart"), x::ui::Tone::Normal);
        });
    });

    this->_profile = x::ui::make_label(this->_state.tr("profile.none"), x::ui::Role::Muted);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(segments);
    layout->addWidget(this->_profile, 1);
    layout->addWidget(open);
    layout->addWidget(language);
    layout->addWidget(theme);
    QObject::connect(open, &QPushButton::clicked, this, [this]() {
        if (!this->_tasks->busy()) this->choose_();
    });
    return header;
}

void xdump::gui::MainWindow::open_(const std::filesystem::path& folder)
{
    this->_tasks->guard([this, &folder]() {
        // Replaced only when the new one could be read
        std::unique_ptr<xdump::workspace::Workspace> workspace = std::make_unique<xdump::workspace::Workspace>(
            this->_state.host, xdump::workspace::this_system(), folder);

        this->_state.workspace = std::move(workspace);
        this->_state.settings.setProfile(folder);
    });
    this->refresh_();
}

void xdump::gui::MainWindow::choose_(void)
{
    const QString folder = QFileDialog::getExistingDirectory(this, this->_state.tr("profile.open"));

    if (!folder.isEmpty()) this->open_(folder.toStdString());
}

void xdump::gui::MainWindow::refresh_(void)
{
    this->_profile->setText(this->_state.workspace
        ? QString::fromStdString(this->_state.workspace->profile().name() + " — " + this->_state.folder().string())
        : this->_state.tr("profile.none"));
    this->_editor->refresh();
    this->_sync->refresh();
    this->_modules->refresh(); // last: asked in a task
}

void xdump::gui::MainWindow::closeEvent(QCloseEvent* event)
{
    if (this->_tasks->busy()) {
        this->_tasks->say(this->_state.tr("busy.close"), x::ui::Tone::Warn);
        event->ignore();
        return;
    }
    event->accept();
}
