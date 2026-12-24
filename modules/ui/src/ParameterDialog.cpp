#include <zener/ui/ParameterDialog.hpp>

#include "EngineeringText.hpp"
#include "OverloadText.hpp"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QStringList>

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
        {"shunt_resistance", "Shunt resistance (Ω)"},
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
        {"leakage_current", "Base leakage current (A)"},
        {"leakage_resistance", "Leakage resistance (Ω)"},
        {"low_time", "Low time (s)"},
        {"low_voltage", "Low voltage (V)"},
        {"offset", "Offset (V)"},
        {"output_resistance", "Output resistance (Ω)"},
        {"power_rating", "Power rating (W)"},
        {"voltage_rating", "Voltage rating (V)"},
        {"emitter_base_breakdown", "Emitter-base breakdown voltage (V)"},
        {"source_drop", "Output source drop (V)"},
        {"sink_drop", "Output sink drop (V)"},
        {"source_current", "Output source current (A)"},
        {"sink_current", "Output sink current (A)"},
        {"quiescent_current", "Quiescent current (A)"},
        {"gain_bandwidth", "Gain-bandwidth product (Hz)"},
        {"output_bandwidth", "Output bandwidth (Hz)"},
        {"output_current", "Output current (A)"},
        {"output_offset_voltage", "Output offset voltage (V)"},
        {"slew_rate", "Slew rate (V/s)"},
        {"threshold_voltage", "Threshold voltage (V)"},
        {"transconductance", "Transconductance (A/V²)"},
    };
    const auto label = labels.find(parameter);
    return label == labels.end() ? QString::fromUtf8(parameter.data(), static_cast<qsizetype>(parameter.size()))
                                 : label->second;
}

QString formatPart(const contracts::Part& part)
{
    return QString::fromStdString(part.number + " — " + part.manufacturer + " (" + part.package + ")");
}

std::optional<double> limitMaximum(const contracts::Limit& limit, const contracts::Component& component,
                                   const contracts::ComponentDescriptor& descriptor)
{
    if (limit.maximum) {
        return limit.maximum;
    }
    if (limit.maximum_parameter) {
        if (const auto found = component.parameters.find(*limit.maximum_parameter);
            found != component.parameters.end()) {
            return found->second;
        }
        if (const auto found = descriptor.parameters.find(*limit.maximum_parameter);
            found != descriptor.parameters.end()) {
            return found->second;
        }
    }
    return std::nullopt;
}

QString formatRatings(const contracts::Component& component, const contracts::ComponentDescriptor& descriptor)
{
    if (!descriptor.limits || descriptor.limits->empty()) {
        return "No ratings";
    }
    QStringList lines;
    for (const auto& limit : *descriptor.limits) {
        const auto maximum = limitMaximum(limit, component, descriptor);
        if (!maximum) {
            continue;
        }
        lines.append(formatLimitName(limit.name) + ": " + engineeringText(*maximum, unitOfQuantity(limit.quantity)));
    }
    return lines.isEmpty() ? "No ratings" : lines.join('\n');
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
    buildForm(component, nullptr);
}

ParameterDialog::ParameterDialog(const contracts::Component& component, const contracts::ComponentDescriptor& descriptor,
                                 QWidget* parent)
    : QDialog(parent)
    , componentId(component.id)
    , originalReference(component.reference)
    , original(component.parameters)
    , referenceField(new QLineEdit(QString::fromStdString(component.reference)))
{
    buildForm(component, &descriptor);
}

void ParameterDialog::buildForm(const contracts::Component& component, const contracts::ComponentDescriptor* descriptor)
{
    setWindowTitle(QString::fromStdString(component.reference));
    auto* form = new QFormLayout(this);
    if (descriptor != nullptr) {
        if (descriptor->part) {
            auto* partLabel = new QLabel(formatPart(*descriptor->part), this);
            partLabel->setObjectName("part_label");
            form->addRow("Part", partLabel);
        }
        auto* ratingsLabel = new QLabel(formatRatings(component, *descriptor), this);
        ratingsLabel->setObjectName("ratings_label");
        form->addRow("Ratings", ratingsLabel);
    }
    referenceField->setObjectName("reference");
    referenceField->setAccessibleName("Reference");
    referenceField->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[A-Za-z][A-Za-z0-9]*"), referenceField));
    connect(referenceField, &QLineEdit::textChanged, this, &ParameterDialog::updateAccept);
    form->addRow("Reference", referenceField);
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
