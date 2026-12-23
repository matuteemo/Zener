#include <zener/ui/ParameterDialog.hpp>

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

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
        {"amplitude", "Amplitude (V)"},
        {"bandwidth", "Bandwidth at unity gain (Hz)"},
        {"breakdown_voltage", "Breakdown voltage (V)"},
        {"capacitance", "Capacitance (F)"},
        {"current_gain", "Current gain"},
        {"drain_resistance", "Drain resistance (Ω)"},
        {"early_voltage", "Early voltage (V)"},
        {"frequency", "Frequency (Hz)"},
        {"gain", "Open-loop gain"},
        {"high_time", "High time (s)"},
        {"high_voltage", "High voltage (V)"},
        {"inductance", "Inductance (H)"},
        {"input_offset_voltage", "Input offset voltage (V)"},
        {"input_resistance", "Input resistance (Ω)"},
        {"knee_current", "Knee current (A)"},
        {"leakage_resistance", "Leakage resistance (Ω)"},
        {"low_time", "Low time (s)"},
        {"low_voltage", "Low voltage (V)"},
        {"offset", "Offset (V)"},
        {"output_resistance", "Output resistance (Ω)"},
        {"slew_rate", "Slew rate (V/s)"},
        {"threshold_voltage", "Threshold voltage (V)"},
        {"transconductance", "Transconductance (A/V²)"},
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
    , originalReference(component.reference)
    , original(component.parameters)
    , referenceField(new QLineEdit(QString::fromStdString(component.reference)))
{
    setWindowTitle(QString::fromStdString(component.reference));
    auto* form = new QFormLayout(this);
    auto* referenceGroup = new QGroupBox("Reference", this);
    auto* referenceLayout = new QVBoxLayout(referenceGroup);
    referenceField->setObjectName("reference");
    referenceField->setAccessibleName("Reference");
    referenceField->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[A-Za-z][A-Za-z0-9]*"), referenceField));
    connect(referenceField, &QLineEdit::textChanged, this, &ParameterDialog::updateAccept);
    referenceLayout->addWidget(referenceField);
    form->addRow(referenceGroup);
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
    if (const auto reference = referenceField->text().toStdString(); reference != originalReference) {
        edition.reference = reference;
    }
    return edition.parameters.empty() && !edition.reference ? std::nullopt : std::optional{edition};
}

void ParameterDialog::updateAccept()
{
    acceptButton->setEnabled(referenceField->hasAcceptableInput() && std::ranges::all_of(fields, [](const auto& entry) {
        return valueOf(*entry.second).has_value();
    }));
}

}
