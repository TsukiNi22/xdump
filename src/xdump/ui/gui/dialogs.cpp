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
##  @file dialogs.cpp

File Description:
##  Dialog of a text read before an answer
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/gui/dialogs.hpp"
#include "x/ui/widgets/basics.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QDialog>

bool xdump::gui::review_dialog(QWidget* parent, const x::design::Texts& texts, const xdump::gui::Review& review)
{
    QDialog dialog(parent);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QPlainTextEdit* text = new QPlainTextEdit(&dialog);
    QDialogButtonBox* buttons = new QDialogButtonBox(&dialog);
    QPushButton* cancel = x::ui::make_button(x::ui::translate(texts, "action.cancel"), x::ui::ButtonKind::Normal);
    QPushButton* accept = x::ui::make_button(review.accept, review.danger ? x::ui::ButtonKind::Danger : x::ui::ButtonKind::Primary);

    dialog.setWindowTitle(review.title);
    dialog.resize(720, 480);
    text->setReadOnly(true);
    text->setPlainText(review.text);
    text->setLineWrapMode(QPlainTextEdit::NoWrap);
    text->setFont(QFont(x::ui::monospace_family()));
    buttons->addButton(cancel, QDialogButtonBox::RejectRole);
    buttons->addButton(accept, QDialogButtonBox::AcceptRole);
    layout->addWidget(x::ui::make_label(review.intro, x::ui::Role::Muted));
    layout->addWidget(text, 1);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    (review.danger ? cancel : accept)->setFocus();
    return dialog.exec() == QDialog::Accepted;
}
