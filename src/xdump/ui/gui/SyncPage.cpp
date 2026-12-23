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
##  @file SyncPage.cpp

File Description:
##  Sync page: target of the sync, review of what goes each way, push and pull
\**************************************************************/
#define _Exception
#include <utils/utils.hpp>
#include "xdump/core/safety/secrets.hpp"
#include "xdump/ui/gui/SyncPage.hpp"
#include "xdump/ui/gui/dialogs.hpp"
#include "xdump/core/sync/git.hpp"
#include "x/ui/widgets/basics.hpp"
#include <QInputDialog>
#include <QMessageBox>
#include <QFileDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <utility>
#include <memory>

static QString findings_text(const std::vector<xdump::safety::Finding>& findings)
{
    QString text;

    for (const xdump::safety::Finding& finding: findings)
        text += QString::fromStdString(xdump::safety::finding_line(finding)) + "\n";
    return text;
}

static QString changes_text(const xdump::sync::FolderReview& review)
{
    QString text;

    for (const xdump::sync::Change& change: review.changes)
        text += (change.removal ? "- " : "+ ") + QString::fromStdString(change.file.string()) + "\n";
    return text + findings_text(review.findings);
}

xdump::gui::SyncPage::SyncPage(xdump::gui::State& state, xdump::gui::Tasks& tasks, std::function<void(void)> changed, QWidget* parent)
: QWidget(parent), _state{state}, _tasks{tasks}, _changed{std::move(changed)}
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    QHBoxLayout* targets = new QHBoxLayout();
    QHBoxLayout* actions = new QHBoxLayout();
    QPushButton* folder = x::ui::make_button(state.tr("sync.usefolder"), x::ui::ButtonKind::Normal);
    QPushButton* git = x::ui::make_button(state.tr("sync.usegit"), x::ui::ButtonKind::Normal);

    this->_status = x::ui::make_label(QString(), x::ui::Role::Body);
    this->_off = x::ui::make_button(state.tr("sync.off"), x::ui::ButtonKind::Ghost);
    this->_push = x::ui::make_button(state.tr("sync.push"), x::ui::ButtonKind::Primary);
    this->_pull = x::ui::make_button(state.tr("sync.pull"), x::ui::ButtonKind::Normal);
    targets->addWidget(folder);
    targets->addWidget(git);
    targets->addWidget(this->_off);
    targets->addStretch(1);
    actions->addWidget(this->_push);
    actions->addWidget(this->_pull);
    actions->addStretch(1);
    layout->addWidget(this->_status);
    layout->addLayout(targets);
    layout->addLayout(actions);
    layout->addStretch(1);

    QObject::connect(folder, &QPushButton::clicked, this, [this]() {this->useFolder_();});
    QObject::connect(git, &QPushButton::clicked, this, [this]() {this->useGit_();});
    QObject::connect(this->_off, &QPushButton::clicked, this, [this]() {
        this->_tasks.guard([this]() {
            this->_state.settings.setSyncFolder(this->_state.folder(), {});
            this->refresh();
        });
    });
    QObject::connect(this->_push, &QPushButton::clicked, this, [this]() {
        if (this->_state.settings.syncFolder(this->_state.folder()).empty()) this->pushGit_();
        else this->syncFolder_(xdump::sync::Direction::Push);
    });
    QObject::connect(this->_pull, &QPushButton::clicked, this, [this]() {
        if (this->_state.settings.syncFolder(this->_state.folder()).empty()) this->pullGit_();
        else this->syncFolder_(xdump::sync::Direction::Pull);
    });
}

void xdump::gui::SyncPage::refresh(void)
{
    this->setEnabled(this->_state.workspace != nullptr);
    if (!this->_state.workspace) return;

    this->_tasks.guard([this]() {
        const std::filesystem::path folder = this->_state.settings.syncFolder(this->_state.folder());
        xdump::sync::GitSync git(this->_state.host, this->_state.folder());
        const bool repository = folder.empty() && git.repository();
        QString status = this->_state.tr("sync.none");

        if (!folder.empty()) {
            const std::string path = folder.string();
            status = QString::fromStdString(this->_state.texts.get("sync.folder", {{"path", path}}));
        } else if (repository) {
            const std::string remote = git.remote();
            status = remote.empty() ? this->_state.tr("sync.gitlocal")
                : QString::fromStdString(this->_state.texts.get("sync.git", {{"remote", remote}}));
        }
        this->_status->setText(status);
        this->_off->setVisible(!folder.empty());
        this->_push->setEnabled(!folder.empty() || repository);
        this->_pull->setEnabled(!folder.empty() || repository);
    });
}

xdump::sync::FolderPair xdump::gui::SyncPage::pair_(void) const
{
    return {this->_state.folder(), this->_state.settings.syncFolder(this->_state.folder()), this->_state.data};
}

// The profile changed on disk: read again, to be approved again
void xdump::gui::SyncPage::pulled_(void)
{
    this->_state.workspace->reload();
    this->_changed();
}

void xdump::gui::SyncPage::useFolder_(void)
{
    const QString folder = QFileDialog::getExistingDirectory(this->window(), this->_state.tr("sync.usefolder"));

    if (folder.isEmpty()) return;
    this->_tasks.guard([this, &folder]() {
        this->_state.settings.setSyncFolder(this->_state.folder(), folder.toStdString());
        this->refresh();
    });
}

void xdump::gui::SyncPage::useGit_(void)
{
    bool accepted = false;
    const QString url = QInputDialog::getText(this->window(), this->_state.tr("sync.usegit"), this->_state.tr("sync.url"),
        QLineEdit::Normal, {}, &accepted).trimmed();

    if (!accepted || url.isEmpty()) return;
    this->_tasks.guard([this, &url]() {
        xdump::sync::GitSync git(this->_state.host, this->_state.folder());

        git.setRemote(url.toStdString());
        this->_state.settings.setSyncFolder(this->_state.folder(), {});
        this->refresh();
    });
}

void xdump::gui::SyncPage::syncFolder_(const xdump::sync::Direction direction)
{
    this->_tasks.guard([this, direction]() {
        const xdump::sync::FolderPair pair = this->pair_();
        xdump::sync::FolderReview review = xdump::sync::review_folder(pair, direction);

        if (!review.conflicts.empty()) {
            QMessageBox box(this->window());
            QString files;

            for (const std::filesystem::path& file: review.conflicts)
                files += QString::fromStdString(file.string()) + "\n";
            box.setText(this->_state.tr("sync.conflict"));
            box.setInformativeText(files);
            const QPushButton* local = box.addButton(this->_state.tr("sync.keep.local"), QMessageBox::ActionRole);
            const QPushButton* remote = box.addButton(this->_state.tr("sync.keep.remote"), QMessageBox::ActionRole);
            box.setDefaultButton(box.addButton(QMessageBox::Cancel));
            box.exec();
            if (box.clickedButton() != local && box.clickedButton() != remote) return;
            review = xdump::sync::review_folder(pair, direction,
                box.clickedButton() == local ? xdump::sync::Keep::Local : xdump::sync::Keep::Remote);
        }
        if (!review.changes.empty() && !xdump::gui::review_dialog(this->window(), this->_state.texts, {this->_state.tr(direction == xdump::sync::Direction::Push ? "sync.push" : "sync.pull"), this->_state.tr("sync.write"),
                changes_text(review), this->_state.tr("sync.accept")}))
            return;

        // With no change too: what both sides hold is remembered
        const std::string count = std::to_string(xdump::sync::apply_folder(pair, review));

        this->_tasks.say(QString::fromStdString(this->_state.texts.get("sync.done", {{"n", count}})));
        if (direction == xdump::sync::Direction::Pull) this->pulled_();
    });
}

void xdump::gui::SyncPage::pushGit_(void)
{
    xdump::host::IHost* host = &this->_state.host;
    xdump::gui::Tasks* tasks = &this->_tasks;
    const std::filesystem::path folder = this->_state.folder();
    const std::shared_ptr<xdump::sync::Committed> committed = std::make_shared<xdump::sync::Committed>();
    const std::shared_ptr<xdump::sync::Outgoing> outgoing = std::make_shared<xdump::sync::Outgoing>();

    // The commit is automatic, a secret stops it; the push waits for an answer
    this->_tasks.start([host, folder, committed, outgoing](x::app::JobControl&) {
        xdump::sync::GitSync git(*host, folder);

        *committed = git.commit(xdump::sync::sync_message());
        if (!xdump::safety::blocks(committed->findings)) *outgoing = git.outgoing();
    }, [this, host, tasks, folder, committed, outgoing]() {
        const std::vector<xdump::safety::Finding>& findings = xdump::safety::blocks(committed->findings)
            ? committed->findings : outgoing->findings;

        if (xdump::safety::blocks(findings)) {
            tasks->append(findings_text(findings).toStdString());
            tasks->say(this->_state.tr("sync.secret"), x::ui::Tone::Danger);
            return;
        }
        if (outgoing->commits == 0) {
            tasks->say(this->_state.tr("sync.nothing"), x::ui::Tone::Normal);
            return;
        }

        const bool open = outgoing->visibility == xdump::sync::Visibility::Public;
        const std::string count = std::to_string(outgoing->commits);
        QString intro = QString::fromStdString(this->_state.texts.get("sync.outgoing", {{"n", count}, {"remote", outgoing->remote}}));

        if (open) intro += "\n" + this->_state.tr("sync.public");
        else if (outgoing->visibility == xdump::sync::Visibility::Private) intro += "\n" + this->_state.tr("sync.private");
        else intro += "\n" + this->_state.tr("sync.unknown");
        if (!xdump::gui::review_dialog(this->window(), this->_state.texts, {this->_state.tr("sync.push"), intro, findings_text(findings), this->_state.tr("sync.push"), open}))
            return;

        tasks->start([host, folder, tasks](x::app::JobControl&) {
            xdump::sync::GitSync git(*host, folder);
            const x::app::CommandResult result = git.push([tasks](std::string_view line) {tasks->append(line);});

            if (result.code != 0)
                throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "git push failed");
        }, [this]() {this->refresh();});
    });
}

void xdump::gui::SyncPage::pullGit_(void)
{
    xdump::host::IHost* host = &this->_state.host;
    xdump::gui::Tasks* tasks = &this->_tasks;
    const std::filesystem::path folder = this->_state.folder();

    this->_tasks.start([host, folder, tasks](x::app::JobControl&) {
        xdump::sync::GitSync git(*host, folder);

        for (const xdump::safety::Finding& finding: git.commit(xdump::sync::sync_message()).findings)
            tasks->append(xdump::safety::finding_line(finding));

        const x::app::CommandResult result = git.pull([tasks](std::string_view line) {tasks->append(line);});

        if (result.code != 0)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction,
                "git pull failed: when both sides have commits, merge them with git");
    }, [this]() {this->pulled_();});
}
