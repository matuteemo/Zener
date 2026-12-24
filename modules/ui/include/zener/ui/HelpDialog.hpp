#pragma once

#include <QDialog>
#include <QString>

namespace zener::ui {

class HelpDialog : public QDialog {
    Q_OBJECT

public:
    explicit HelpDialog(const QString& content, QWidget* parent = nullptr);
};

}
