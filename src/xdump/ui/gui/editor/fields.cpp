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
##  @file fields.cpp

File Description:
##  Widgets of the editor and their content from and to a module
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/gui/EditorPage.hpp"
#include "x/ui/widgets/basics.hpp"
#include <QRegularExpression>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>

static std::vector<std::string> words(const QString& text)
{
    static const QRegularExpression separators("[,;\\s]+");
    std::vector<std::string> list;

    for (const QString& word: text.split(separators, Qt::SkipEmptyParts))
        list.push_back(word.toStdString());
    return list;
}

static QString joined(const std::vector<std::string>& list, const char* separator)
{
    QStringList parts;

    for (const std::string& word: list)
        parts << QString::fromStdString(word);
    return parts.join(separator);
}

static QPlainTextEdit* make_lines(QWidget* parent, const QString& name)
{
    QPlainTextEdit* edit = new QPlainTextEdit(parent);

    edit->setAccessibleName(name);
    edit->setTabChangesFocus(true);
    edit->setMaximumHeight(110);
    return edit;
}

static QTableWidget* make_table(QWidget* parent, const QStringList& headers, const QString& name)
{
    QTableWidget* table = new QTableWidget(0, static_cast<int>(headers.size()), parent);

    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setAccessibleName(name);
    table->setMinimumHeight(110);
    x::ui::decorate_view(table);
    return table;
}

static void add_cells(QTableWidget* table, const std::vector<std::string>& cells)
{
    const int row = table->rowCount();

    table->insertRow(row);
    for (std::size_t i = 0; i < cells.size(); ++i)
        table->setItem(row, static_cast<int>(i), new QTableWidgetItem(QString::fromStdString(cells[i])));
}

// A row whose last column is a box to tick
static void add_row(QTableWidget* table, const std::vector<std::string>& cells, const bool checked)
{
    const int row = table->rowCount();
    QTableWidgetItem* box = new QTableWidgetItem();

    add_cells(table, cells);
    box->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
    box->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    table->setItem(row, static_cast<int>(cells.size()), box);
}

static std::string cell(const QTableWidget* table, const int row, const int column)
{
    const QTableWidgetItem* item = table->item(row, column);

    return item == nullptr ? std::string() : item->text().trimmed().toStdString();
}

static bool ticked(const QTableWidget* table, const int row, const int column)
{
    const QTableWidgetItem* item = table->item(row, column);

    return item != nullptr && item->checkState() == Qt::Checked;
}

// A title, a table, and the buttons that add and delete its rows
static void add_block(QVBoxLayout* layout, QTableWidget* table, const QString& title, const QString& add, const QString& drop,
    std::function<void(void)> addRow)
{
    QHBoxLayout* bar = new QHBoxLayout();
    QPushButton* addButton = x::ui::make_button(add, x::ui::ButtonKind::Normal);
    QPushButton* dropButton = x::ui::make_button(drop, x::ui::ButtonKind::Ghost);

    bar->addWidget(addButton);
    bar->addWidget(dropButton);
    bar->addStretch(1);
    layout->addWidget(x::ui::make_label(title, x::ui::Role::Subtitle));
    layout->addWidget(table);
    layout->addLayout(bar);

    QObject::connect(addButton, &QPushButton::clicked, table, std::move(addRow));
    QObject::connect(dropButton, &QPushButton::clicked, table, [table]() {
        if (table->currentRow() >= 0) table->removeRow(table->currentRow());
    });
}

QWidget* xdump::gui::EditorPage::formPanel_(void)
{
    QWidget* panel = new QWidget(this);
    QFormLayout* form = new QFormLayout(panel);

    this->_title = new QLineEdit(panel);
    this->_description = new QLineEdit(panel);
    this->_category = new QLineEdit(panel);
    this->_needs = new QLineEdit(panel);
    this->_families = new QLineEdit(panel);
    this->_desktops = new QLineEdit(panel);
    this->_optional = new QCheckBox(this->_state.tr("editor.optional"), panel);
    this->_packages = make_lines(panel, this->_state.tr("editor.packages"));
    this->_fedora = make_lines(panel, "Fedora");
    this->_debian = make_lines(panel, "Debian");
    this->_arch = make_lines(panel, "Arch");
    this->_flatpaks = make_lines(panel, this->_state.tr("editor.flatpaks"));

    form->addRow(this->_state.tr("editor.title"), this->_title);
    form->addRow(this->_state.tr("editor.description"), this->_description);
    form->addRow(this->_state.tr("editor.category"), this->_category);
    form->addRow(this->_state.tr("editor.needs"), this->_needs);
    form->addRow(this->_state.tr("editor.families"), this->_families);
    form->addRow(this->_state.tr("editor.desktops"), this->_desktops);
    form->addRow(QString(), this->_optional);
    form->addRow(this->_state.tr("editor.packages"), this->_packages);
    form->addRow("Fedora", this->_fedora);
    form->addRow("Debian", this->_debian);
    form->addRow("Arch", this->_arch);
    form->addRow(this->_state.tr("editor.flatpaks"), this->_flatpaks);
    return panel;
}

QWidget* xdump::gui::EditorPage::tablesPanel_(void)
{
    QWidget* panel = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(panel);
    const QString drop = this->_state.tr("editor.delete");

    this->_files = make_table(panel, {this->_state.tr("editor.source"), this->_state.tr("editor.target"), this->_state.tr("editor.link")},
        this->_state.tr("editor.files"));
    this->_services = make_table(panel, {this->_state.tr("editor.unit"), this->_state.tr("editor.system")},
        this->_state.tr("editor.services"));

    layout->setContentsMargins(0, 0, 0, 0);
    add_block(layout, this->_files, this->_state.tr("editor.files"), this->_state.tr("editor.addfile"), drop,
        [this]() {this->addFile_();});
    add_block(layout, this->_services, this->_state.tr("editor.services"), this->_state.tr("editor.addservice"), drop,
        [this]() {add_row(this->_services, {""}, false);});
    layout->addWidget(this->desktopPanel_());
    return panel;
}

QWidget* xdump::gui::EditorPage::desktopPanel_(void)
{
    QWidget* panel = new QWidget(this);
    QVBoxLayout* layout = new QVBoxLayout(panel);
    QFormLayout* theme = new QFormLayout();
    const QString drop = this->_state.tr("editor.delete");

    this->_scheme = new QComboBox(panel);
    this->_scheme->addItem(this->_state.tr("editor.unchanged"), QString());
    for (const char* scheme: {"default", "prefer-dark", "prefer-light"})
        this->_scheme->addItem(scheme, QString(scheme));
    this->_gtk = new QLineEdit(panel);
    this->_icons = new QLineEdit(panel);
    this->_cursor = new QLineEdit(panel);
    this->_shortcuts = make_table(panel, {this->_state.tr("editor.shortcutname"), this->_state.tr("editor.binding"),
        this->_state.tr("editor.command")}, this->_state.tr("editor.shortcuts"));
    this->_settings = make_table(panel, {this->_state.tr("editor.schema"), this->_state.tr("editor.key"),
        this->_state.tr("editor.value")}, this->_state.tr("editor.settings"));

    theme->addRow(this->_state.tr("editor.colorscheme"), this->_scheme);
    theme->addRow(this->_state.tr("editor.gtk"), this->_gtk);
    theme->addRow(this->_state.tr("editor.icons"), this->_icons);
    theme->addRow(this->_state.tr("editor.cursor"), this->_cursor);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(x::ui::make_label(this->_state.tr("editor.theme"), x::ui::Role::Subtitle));
    layout->addLayout(theme);
    add_block(layout, this->_shortcuts, this->_state.tr("editor.shortcuts"), this->_state.tr("editor.addshortcut"), drop,
        [this]() {add_cells(this->_shortcuts, {"", "", ""});});
    add_block(layout, this->_settings, this->_state.tr("editor.settings"), this->_state.tr("editor.addsetting"), drop,
        [this]() {add_cells(this->_settings, {"", "", ""});});
    return panel;
}

void xdump::gui::EditorPage::fill_(const xdump::profile::Module& module)
{
    const std::map<std::string, std::vector<std::string>>& families = module.familyPackages;

    this->_title->setText(QString::fromStdString(module.title));
    this->_description->setText(QString::fromStdString(module.description));
    this->_category->setText(QString::fromStdString(module.category));
    this->_needs->setText(joined(module.needs, ", "));
    this->_families->setText(joined(module.when.families, ", "));
    this->_desktops->setText(joined(module.when.desktops, ", "));
    this->_optional->setChecked(module.optional);
    this->_packages->setPlainText(joined(module.packages, "\n"));
    this->_fedora->setPlainText(families.contains("fedora") ? joined(families.at("fedora"), "\n") : QString());
    this->_debian->setPlainText(families.contains("debian") ? joined(families.at("debian"), "\n") : QString());
    this->_arch->setPlainText(families.contains("arch") ? joined(families.at("arch"), "\n") : QString());
    this->_flatpaks->setPlainText(joined(module.flatpaks, "\n"));

    this->_files->setRowCount(0);
    for (const xdump::profile::FileEntry& entry: module.files)
        add_row(this->_files, {entry.source, entry.target}, entry.mode == xdump::profile::FileMode::Link);
    this->_services->setRowCount(0);
    for (const xdump::profile::ServiceEntry& entry: module.services)
        add_row(this->_services, {entry.name}, !entry.user);

    this->_scheme->setCurrentIndex(std::max(0, this->_scheme->findData(QString::fromStdString(module.theme.colorScheme))));
    this->_gtk->setText(QString::fromStdString(module.theme.gtk));
    this->_icons->setText(QString::fromStdString(module.theme.icons));
    this->_cursor->setText(QString::fromStdString(module.theme.cursor));
    this->_shortcuts->setRowCount(0);
    for (const xdump::profile::ShortcutEntry& entry: module.shortcuts)
        add_cells(this->_shortcuts, {entry.name, entry.binding, entry.command});
    this->_settings->setRowCount(0);
    for (const xdump::profile::SettingEntry& entry: module.settings)
        add_cells(this->_settings, {entry.schema, entry.key, entry.value});
}

xdump::profile::Module xdump::gui::EditorPage::read_(void) const
{
    xdump::profile::Module module = *this->_module; // names and scripts stay
    const std::pair<const char*, const QPlainTextEdit*> families[] = {{"fedora", this->_fedora}, {"debian", this->_debian}, {"arch", this->_arch}};

    module.title = this->_title->text().trimmed().toStdString();
    module.description = this->_description->text().trimmed().toStdString();
    module.category = this->_category->text().trimmed().toStdString();
    module.needs = words(this->_needs->text());
    module.when.families = words(this->_families->text());
    module.when.desktops = words(this->_desktops->text());
    module.optional = this->_optional->isChecked();
    module.packages = words(this->_packages->toPlainText());
    module.familyPackages.clear();
    for (const auto &[family, edit]: families) {
        std::vector<std::string> list = words(edit->toPlainText());
        if (!list.empty()) module.familyPackages[family] = std::move(list);
    }
    module.flatpaks = words(this->_flatpaks->toPlainText());

    module.files.clear();
    for (int row = 0; row < this->_files->rowCount(); ++row) {
        const xdump::profile::FileMode mode = ticked(this->_files, row, 2) ? xdump::profile::FileMode::Link : xdump::profile::FileMode::Copy;
        if (!cell(this->_files, row, 0).empty())
            module.files.push_back({cell(this->_files, row, 0), cell(this->_files, row, 1), mode});
    }
    module.services.clear();
    for (int row = 0; row < this->_services->rowCount(); ++row)
        if (!cell(this->_services, row, 0).empty())
            module.services.push_back({cell(this->_services, row, 0), !ticked(this->_services, row, 1)});

    module.theme = {this->_scheme->currentData().toString().toStdString(), this->_gtk->text().trimmed().toStdString(),
        this->_icons->text().trimmed().toStdString(), this->_cursor->text().trimmed().toStdString()};
    module.shortcuts.clear();
    for (int row = 0; row < this->_shortcuts->rowCount(); ++row)
        if (!cell(this->_shortcuts, row, 0).empty())
            module.shortcuts.push_back({cell(this->_shortcuts, row, 0), cell(this->_shortcuts, row, 1), cell(this->_shortcuts, row, 2)});
    module.settings.clear();
    for (int row = 0; row < this->_settings->rowCount(); ++row)
        if (!cell(this->_settings, row, 1).empty())
            module.settings.push_back({cell(this->_settings, row, 0), cell(this->_settings, row, 1), cell(this->_settings, row, 2)});
    return module;
}
