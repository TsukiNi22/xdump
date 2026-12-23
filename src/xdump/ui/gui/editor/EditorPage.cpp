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
##  @file EditorPage.cpp

File Description:
##  Editor page: module list and the changes written into the profile
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/profile/editor.hpp"
#include "xdump/core/profile/reader.hpp"
#include "xdump/ui/gui/EditorPage.hpp"
#include "x/ui/widgets/controls.hpp"
#include "x/ui/widgets/basics.hpp"
#include <QInputDialog>
#include <QFileDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <utility>
#include <QDir>

xdump::gui::EditorPage::EditorPage(xdump::gui::State& state, xdump::gui::Tasks& tasks, std::function<void(void)> changed, QWidget* parent)
: QWidget(parent), _state{state}, _tasks{tasks}, _changed{std::move(changed)}
{
    QHBoxLayout* layout = new QHBoxLayout(this);
    QVBoxLayout* side = new QVBoxLayout();
    QVBoxLayout* main = new QVBoxLayout();
    QHBoxLayout* columns = new QHBoxLayout();
    QPushButton* create = x::ui::make_button(state.tr("editor.new"), x::ui::ButtonKind::Normal);
    QPushButton* remove = x::ui::make_button(state.tr("editor.remove"), x::ui::ButtonKind::Danger);
    QPushButton* save = x::ui::make_button(state.tr("editor.save"), x::ui::ButtonKind::Primary);

    this->_list = new QListWidget(this);
    this->_list->setAccessibleName(state.tr("page.modules"));
    this->_list->setMaximumWidth(200);
    this->_form = new QWidget(this);
    columns->addWidget(this->formPanel_());
    columns->addWidget(this->tablesPanel_());
    this->_form->setLayout(columns);

    side->addWidget(this->_list, 1);
    side->addWidget(create);
    side->addWidget(remove);
    main->addWidget(x::ui::scrolled(this->_form), 1);
    main->addWidget(save, 0, Qt::AlignRight);
    layout->addLayout(side);
    layout->addLayout(main, 1);

    QObject::connect(this->_list, &QListWidget::currentTextChanged, this, [this](const QString& name) {this->show_(name.toStdString());});
    QObject::connect(save, &QPushButton::clicked, this, [this]() {this->save_();});
    QObject::connect(create, &QPushButton::clicked, this, [this]() {this->create_();});
    QObject::connect(remove, &QPushButton::clicked, this, [this]() {this->remove_();});
}

void xdump::gui::EditorPage::refresh(void)
{
    const std::string shown = this->_module ? this->_module->name : std::string();

    this->_list->clear();
    this->_module.reset();
    this->_form->setEnabled(false);
    if (!this->_state.workspace) return;

    for (const xdump::profile::Module& module: this->_state.workspace->profile().modules()) {
        this->_list->addItem(QString::fromStdString(module.name));
        if (module.name == shown) this->_list->setCurrentRow(this->_list->count() - 1);
    }
    if (this->_list->currentRow() < 0 && this->_list->count() > 0) this->_list->setCurrentRow(0);
}

void xdump::gui::EditorPage::show_(const std::string& name)
{
    this->_module.reset();
    this->_form->setEnabled(false);
    if (name.empty() || !this->_state.workspace) return;

    this->_tasks.guard([this, &name]() {
        // The file itself: the profile adds its own names and conditions
        this->_module = xdump::profile::read_module(this->_state.folder() / "modules" / name);
        this->fill_(*this->_module);
        this->_form->setEnabled(true);
    });
}

// The profile read again, then every page
void xdump::gui::EditorPage::changed_(const std::string& shown)
{
    this->_state.workspace->reload();
    this->refresh();
    for (int row = 0; row < this->_list->count(); ++row)
        if (this->_list->item(row)->text().toStdString() == shown) this->_list->setCurrentRow(row);
    this->_tasks.say(this->_state.tr("editor.saved"));
    this->_changed();
}

void xdump::gui::EditorPage::save_(void)
{
    if (!this->_module) return;

    this->_tasks.guard([this]() {
        const xdump::profile::Module module = this->read_();

        xdump::profile::save_module(this->_state.folder(), module);
        this->changed_(module.name);
    });
}

void xdump::gui::EditorPage::create_(void)
{
    if (!this->_state.workspace) return;

    bool accepted = false;
    const QString name = QInputDialog::getText(this->window(), this->_state.tr("editor.new"), this->_state.tr("editor.name"),
        QLineEdit::Normal, {}, &accepted).trimmed();

    if (!accepted || name.isEmpty()) return;
    this->_tasks.guard([this, &name]() {
        xdump::profile::create_module(this->_state.folder(), name.toStdString());
        this->changed_(name.toStdString());
    });
}

void xdump::gui::EditorPage::remove_(void)
{
    if (!this->_module) return;

    const std::string name = this->_module->name;

    if (this->_state.workspace->engine().journal().applied(name)) {
        this->_tasks.say(this->_state.tr("editor.applied"), x::ui::Tone::Warn);
        return;
    }
    if (!x::ui::confirm(this->window(), this->_state.texts, this->_state.tr("editor.remove"), this->_state.tr("editor.removing"), true)) return;
    this->_tasks.guard([this, &name]() {
        xdump::profile::remove_module(this->_state.folder(), name, this->_state.data / "removed");
        this->_module.reset();
        this->changed_("");
    });
}

void xdump::gui::EditorPage::addFile_(void)
{
    if (!this->_module) return;

    const QString file = QFileDialog::getOpenFileName(this->window(), this->_state.tr("editor.addfile"), QDir::homePath(),
        QString(), nullptr, QFileDialog::DontResolveSymlinks);

    if (file.isEmpty()) return;
    this->_tasks.guard([this, &file]() {
        xdump::profile::Module module = this->read_(); // what was typed is not lost

        module.files.push_back(xdump::profile::add_file(this->_state.folder(), module.name,
            file.toStdString(), this->_state.workspace->system().home));
        this->fill_(module);
    });
}
