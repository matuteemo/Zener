#pragma once

#include <zener/contracts/Formats.hpp>

#include <QDialog>

#include <map>
#include <optional>
#include <string>

class QLineEdit;
class QPushButton;

namespace zener::ui {

class ParameterDialog : public QDialog {
    Q_OBJECT

public:
    explicit ParameterDialog(const contracts::Component& component, QWidget* parent = nullptr);

    std::optional<contracts::SetParameters> command() const;

private:
    void updateAccept();

    std::string componentId;
    std::map<std::string, double> original;
    std::map<std::string, QLineEdit*> fields;
    QPushButton* acceptButton;
};

}
