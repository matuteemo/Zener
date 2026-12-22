#include <zener/ui/ParameterDialog.hpp>

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>

#include <algorithm>
#include <cmath>
#include <string_view>

namespace zener::ui {

namespace {

QString labelOf(std::string_view parameter)
{
    static const std::map<std::string_view, QString> labels{
        {"voltage", "Voltage (V)"},
        {"internal_resistance", "Internal resistance (Ω)"},
        {"resistance", "Resistance (Ω)"},
        {"closed_resistance", "Closed resistance (Ω)"},
        {"saturation_current", "Saturation current (A)"},
        {"emission_coefficient", "Emission coefficient"},
        {"series_resistance", "Series resistance (Ω)"},
        {"nominal_current", "Nominal current (A)"},
    };
    const auto label = labels.find(parameter);
    return label == labels.end() ? QString::fromUtf8(parameter.data(), static_cast<qsizetype>(parameter.size()))
                                 : label->second;
}

std::optional<double> valueOf(const QLineEdit& field)
{
    bool isNumber = false;
    const auto value = field.text().toDouble(&isNumber);
    return isNumber && std::isfinite(value) ? std::optional{value} : std::nullopt;
}

}

ParameterDialog::ParameterDialog(const contracts::Component& component, QWidget* parent)
    : QDialog(parent)
    , componentId(component.id)
    , original(component.parameters)
{
    setWindowTitle(QString::fromStdString(component.reference));
    auto* form = new QFormLayout(this);
    for (const auto& [name, value] : original) {
        auto* field = new QLineEdit(QString::number(value, 'g', QLocale::FloatingPointShortest), this);
        field->setObjectName(QString::fromStdString(name));
        connect(field, &QLineEdit::textChanged, this, &ParameterDialog::updateAccept);
        form->addRow(labelOf(name), field);
        fields.emplace(name, field);
    }
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    acceptButton = buttons->button(QDialogButtonBox::Ok);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    form->addRow(buttons);
}

std::optional<contracts::SetParameters> ParameterDialog::command() const
{
    if (result() != QDialog::Accepted) {
        return std::nullopt;
    }
    contracts::SetParameters edition{.component_id = componentId};
    for (const auto& [name, field] : fields) {
        if (const auto value = valueOf(*field); value && *value != original.at(name)) {
            edition.parameters.emplace(name, *value);
        }
    }
    return edition.parameters.empty() ? std::nullopt : std::optional{edition};
}

void ParameterDialog::updateAccept()
{
    acceptButton->setEnabled(std::ranges::all_of(fields, [](const auto& entry) {
        return valueOf(*entry.second).has_value();
    }));
}

}
