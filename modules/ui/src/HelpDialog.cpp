#include <zener/ui/HelpDialog.hpp>

#include <QLabel>
#include <QVBoxLayout>

namespace zener::ui {

HelpDialog::HelpDialog(const QString& content, QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Mouse and keys");
    setModal(false);

    auto* layout = new QVBoxLayout(this);
    auto* text = new QLabel(content, this);
    text->setMargin(8);
    text->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(text);
}

}
