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
##  @file ModulesPage.cpp

File Description:
##  List of the modules and the steps from a selection to a run
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/gui/ModulesPage.hpp"
#include "xdump/core/safety/risk.hpp"
#include "xdump/ui/gui/dialogs.hpp"
#include "x/ui/widgets/basics.hpp"
#include <QInputDialog>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <utility>

enum Column {ColumnName, ColumnCategory, ColumnState, ColumnApplied, ColumnMarks, ColumnCount};

xdump::gui::ModulesPage::ModulesPage(xdump::gui::State& state, xdump::gui::Tasks& tasks, QWidget* parent)
: QWidget(parent), _state{state}, _tasks{tasks}
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    QHBoxLayout* bar = new QHBoxLayout();
    QPushButton* apply = x::ui::make_button(state.tr("apply"), x::ui::ButtonKind::Primary);
    QPushButton* revert = x::ui::make_button(state.tr("revert"), x::ui::ButtonKind::Normal);
    QPushButton* refresh = x::ui::make_button(state.tr("refresh"), x::ui::ButtonKind::Ghost);

    this->_list = new QTreeWidget(this);
    this->_list->setColumnCount(Column::ColumnCount);
    this->_list->setHeaderLabels({state.tr("module"), state.tr("category"), state.tr("state"), state.tr("applied"), state.tr("marks")});
    this->_list->setRootIsDecorated(false);
    this->_list->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    this->_list->setAccessibleName(state.tr("page.modules"));
    x::ui::decorate_view(this->_list);

    this->_trust = x::ui::make_label(QString(), x::ui::Role::Muted);
    this->_approve = x::ui::make_button(state.tr("approve"), x::ui::ButtonKind::Normal);
    bar->addWidget(apply);
    bar->addWidget(revert);
    bar->addWidget(refresh);
    bar->addStretch(1);
    bar->addWidget(this->_trust);
    bar->addWidget(this->_approve);

    layout->addWidget(x::ui::make_label(state.tr("selection"), x::ui::Role::Muted));
    layout->addWidget(this->_list, 1);
    layout->addLayout(bar);

    QObject::connect(apply, &QPushButton::clicked, this, [this]() {this->plan_(false);});
    QObject::connect(revert, &QPushButton::clicked, this, [this]() {this->plan_(true);});
    QObject::connect(refresh, &QPushButton::clicked, this, [this]() {
        if (this->_state.workspace) this->_state.workspace->engine().refresh();
        this->refresh();
    });
    QObject::connect(this->_approve, &QPushButton::clicked, this, [this]() {
        this->_tasks.guard([this]() {
            if (this->approve_()) this->refresh();
        });
    });
}

void xdump::gui::ModulesPage::refresh(void)
{
    this->_list->clear();
    if (!this->_state.workspace) return;

    xdump::workspace::Workspace* workspace = this->_state.workspace.get();
    const std::shared_ptr<std::vector<xdump::plan::ModuleStatus>> modules = std::make_shared<std::vector<xdump::plan::ModuleStatus>>();
    const std::shared_ptr<bool> trusted = std::make_shared<bool>(false);

    this->_tasks.start([workspace, modules, trusted](x::app::JobControl&) {
        *modules = workspace->engine().status();
        *trusted = workspace->engine().trusted();
    }, [this, modules, trusted]() {this->fill_(*modules, *trusted);});
}

std::vector<std::string> xdump::gui::ModulesPage::selected_(void) const
{
    std::vector<std::string> names;

    for (int i = 0; i < this->_list->topLevelItemCount(); ++i) {
        const QTreeWidgetItem* item = this->_list->topLevelItem(i);
        if (item->checkState(Column::ColumnName) == Qt::Checked)
            names.push_back(item->data(Column::ColumnName, Qt::UserRole).toString().toStdString());
    }
    return names;
}

void xdump::gui::ModulesPage::fill_(const std::vector<xdump::plan::ModuleStatus>& modules, const bool trusted)
{
    this->_list->clear();
    for (const xdump::plan::ModuleStatus& module: modules) {
        QTreeWidgetItem* item = new QTreeWidgetItem(this->_list);
        QStringList marks;

        for (const xdump::safety::Risk risk: module.risks)
            marks << QString::fromStdString(xdump::safety::risk_name(risk));
        if (module.optional) marks << this->_state.tr("optional");
        item->setText(Column::ColumnName, QString::fromStdString(module.title));
        item->setData(Column::ColumnName, Qt::UserRole, QString::fromStdString(module.name));
        item->setToolTip(Column::ColumnName, QString::fromStdString(module.description));
        item->setCheckState(Column::ColumnName, Qt::Unchecked);
        item->setText(Column::ColumnCategory, QString::fromStdString(module.category));
        item->setText(Column::ColumnState, this->_state.tr(("state." + xdump::plan::state_name(module.state)).c_str()));
        item->setText(Column::ColumnApplied, module.applied ? this->_state.tr("yes") : QString());
        item->setText(Column::ColumnMarks, marks.join(", "));
    }
    this->_trust->setText(this->_state.tr(trusted ? "trusted" : "untrusted"));
    x::ui::set_tone(this->_trust, trusted ? x::ui::Tone::Ok : x::ui::Tone::Warn);
    this->_approve->setVisible(!trusted);
}

bool xdump::gui::ModulesPage::approve_(void)
{
    if (!this->_state.workspace) return false;

    xdump::plan::Engine& engine = this->_state.workspace->engine();

    if (engine.trusted()) return true;

    QString text = QString::fromStdString(this->_state.folder().string()) + "\n\n";

    for (const std::string& line: engine.review())
        text += QString::fromStdString(line) + "\n";
    if (!xdump::gui::review_dialog(this->window(), this->_state.texts, {this->_state.tr("approve.title"),
            this->_state.tr("approve.intro"), text, this->_state.tr("approve.accept"), true}))
        return false;
    engine.approve();
    return true;
}

void xdump::gui::ModulesPage::plan_(const bool revert)
{
    this->_tasks.guard([this, revert]() {
        if (!this->approve_()) return;

        xdump::workspace::Workspace* workspace = this->_state.workspace.get();
        const std::vector<std::string> names = this->selected_();
        const std::shared_ptr<xdump::plan::Plan> plan = std::make_shared<xdump::plan::Plan>();

        this->_tasks.start([workspace, names, plan, revert](x::app::JobControl&) {
            *plan = revert ? workspace->engine().revert(names) : workspace->engine().apply(names);
        }, [this, plan]() {this->review_(plan);});
    });
}

void xdump::gui::ModulesPage::review_(std::shared_ptr<const xdump::plan::Plan> plan)
{
    for (const std::string& notice: plan->notices)
        this->_tasks.append(notice);
    if (plan->steps.empty()) {
        this->_tasks.say(this->_state.tr("plan.nothing"), x::ui::Tone::Normal);
        this->refresh();
        return;
    }

    const std::string count = std::to_string(plan->steps.size());
    QString intro = QString::fromStdString(this->_state.texts.get("plan.intro", {{"n", count}}));

    if (xdump::plan::needs_root(*plan)) intro += " " + this->_state.tr("plan.root");
    if (!plan->risks.empty()) intro += "\n" + this->_state.tr("plan.risk");
    if (!xdump::gui::review_dialog(this->window(), this->_state.texts, {this->_state.tr(plan->revert ? "plan.revert" : "plan.apply"), intro,
            QString::fromStdString(xdump::plan::shown_plan(*plan, true)),
            this->_state.tr(plan->revert ? "plan.go.revert" : "plan.go.apply"), !plan->risks.empty()}))
        return;

    std::string confirmation;

    if (!plan->risks.empty()) {
        const std::string& host = this->_state.workspace->system().host;
        confirmation = QInputDialog::getText(this->window(), this->_state.tr("confirm.title"),
            QString::fromStdString(this->_state.texts.get("confirm.host", {{"host", host}})), QLineEdit::Normal).toStdString();
        if (confirmation != host) {
            this->_tasks.say(this->_state.tr("confirm.wrong"), x::ui::Tone::Warn);
            return;
        }
    }
    this->run_(std::move(plan), confirmation);
}

void xdump::gui::ModulesPage::run_(std::shared_ptr<const xdump::plan::Plan> plan, const std::string& confirmation)
{
    xdump::workspace::Workspace* workspace = this->_state.workspace.get();
    xdump::gui::Tasks* tasks = &this->_tasks;
    const std::shared_ptr<xdump::plan::Report> report = std::make_shared<xdump::plan::Report>();

    this->_tasks.start([workspace, tasks, plan, confirmation, report](x::app::JobControl&) {
        *report = workspace->run(*plan, confirmation, [tasks](std::string_view line) {tasks->append(line);});
    }, [this, report]() {
        const std::string done = std::to_string(report->done);
        const std::string failed = std::to_string(report->failed);
        const std::string skipped = std::to_string(report->skipped);
        const QString summary = QString::fromStdString(this->_state.texts.get("run.done", {{"done", done}, {"failed", failed}, {"skipped", skipped}}));

        for (const std::string& error: report->errors)
            this->_tasks.append(error);
        this->_tasks.append(summary.toStdString());
        if (report->refused) this->_tasks.say(this->_state.tr("run.refused"), x::ui::Tone::Warn);
        else this->_tasks.say(summary, report->ok() ? x::ui::Tone::Ok : x::ui::Tone::Danger);
        this->_state.workspace->engine().refresh();
        this->refresh();
    });
}
