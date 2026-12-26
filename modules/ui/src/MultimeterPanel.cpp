#include <zener/ui/MultimeterPanel.hpp>

#include "EngineeringText.hpp"
#include "InstrumentSources.hpp"

#include <QComboBox>
#include <QFont>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>

namespace zener::ui {

namespace {

QString unitFor(const std::string& function)
{
    if (function == "current") {
        return "A";
    }
    if (function == "resistance") {
        return "Ω";
    }
    return "V";
}

SourceFilter filterFor(const std::string& function)
{
    if (function == "current") {
        return SourceFilter::Currents;
    }
    if (function == "resistance") {
        return SourceFilter::None;
    }
    return SourceFilter::Voltages;
}

std::string_view pinFor(const std::string& function)
{
    return function == "current" ? "ampere" : "volt_ohm";
}

}

MultimeterPanel::MultimeterPanel(session::ISession& session, std::string componentId, QWidget* parent)
    : QWidget(parent, Qt::Window)
    , usedSession(session)
    , id(std::move(componentId))
    , functionBox(new QComboBox(this))
    , couplingBox(new QComboBox(this))
    , sourceBox(new QComboBox(this))
    , sampleRateField(new QLineEdit(this))
    , bandwidthField(new QLineEdit(this))
    , readingLabel(new QLabel(this))
    , stateLabel(new QLabel(this))
    , rateNoticeLabel(new QLabel(this))
    , errorLabel(new QLabel(this))
{
    setAttribute(Qt::WA_DeleteOnClose);
    buildLayout();
    connectControls();
    refreshSettings();
    refresh();
}

MultimeterPanel::~MultimeterPanel() = default;

const std::string& MultimeterPanel::componentId() const
{
    return id;
}

void MultimeterPanel::buildLayout()
{
    functionBox->setObjectName("function");
    couplingBox->setObjectName("coupling");
    sourceBox->setObjectName("source");
    sampleRateField->setObjectName("sample_rate");
    bandwidthField->setObjectName("bandwidth");
    readingLabel->setObjectName("reading_label");
    stateLabel->setObjectName("state_label");
    rateNoticeLabel->setObjectName("rate_notice_label");
    errorLabel->setObjectName("error_label");
    errorLabel->setStyleSheet("color: #b4533c");

    functionBox->addItem("Voltage", "voltage");
    functionBox->addItem("Current", "current");
    functionBox->addItem("Resistance", "resistance");
    couplingBox->addItem("DC", "dc");
    couplingBox->addItem("AC", "ac");
    couplingBox->addItem("Total", "total");

    auto readingFont = readingLabel->font();
    readingFont.setPointSize(readingFont.pointSize() + 10);
    readingFont.setBold(true);
    readingLabel->setFont(readingFont);
    readingLabel->setAlignment(Qt::AlignCenter);

    auto* root = new QVBoxLayout(this);
    root->addWidget(readingLabel);
    root->addWidget(stateLabel);
    auto* form = new QFormLayout;
    form->addRow("Function", functionBox);
    form->addRow("Mode", couplingBox);
    form->addRow("Source", sourceBox);
    form->addRow("Sample rate (S/s)", sampleRateField);
    form->addRow("Bandwidth (Hz)", bandwidthField);
    root->addLayout(form);
    root->addWidget(rateNoticeLabel);
    root->addWidget(errorLabel);
}

void MultimeterPanel::connectControls()
{
    connect(functionBox, &QComboBox::activated, this, [this] { applySettings(true); });
    connect(couplingBox, &QComboBox::activated, this, [this] { refresh(); });
    connect(sourceBox, &QComboBox::activated, this, [this] { applySettings(false); });
    connect(sampleRateField, &QLineEdit::editingFinished, this, [this] { applySettings(false); });
    connect(bandwidthField, &QLineEdit::editingFinished, this, [this] { applySettings(false); });
}

void MultimeterPanel::refresh()
{
    const auto settings = usedSession.multimeterSettings(id);
    if (!settings) {
        return;
    }
    const auto reading = usedSession.multimeterReading(id).value_or(instruments::MultimeterReading{});
    updateEnabledControls(settings->function);
    updateReading(*settings, reading);
    rateNoticeLabel->setText(rateWarning(settings->sample_rate, reading.sampleRate));
    errorLabel->setText(lastError);
}

void MultimeterPanel::refreshSettings()
{
    const auto settings = usedSession.multimeterSettings(id);
    if (!settings) {
        return;
    }
    {
        const QSignalBlocker blockFunction(functionBox);
        const QSignalBlocker blockRate(sampleRateField);
        const QSignalBlocker blockBandwidth(bandwidthField);
        functionBox->setCurrentIndex(functionBox->findData(QString::fromStdString(settings->function)));
        sampleRateField->setText(formatNumber(settings->sample_rate));
        bandwidthField->setText(formatOptionalNumber(settings->bandwidth));
    }
    updateEnabledControls(settings->function);
    refreshSources();
}

void MultimeterPanel::refreshSources()
{
    setWindowTitle(instrumentTitle(usedSession, "Multimeter", id));
    const auto settings = usedSession.multimeterSettings(id);
    const auto function = settings ? settings->function : std::string("voltage");
    const SourceSelection current =
        settings ? SourceSelection{.source = settings->source, .probeId = settings->probe_id} : SourceSelection{};
    const auto list = instrumentSourceList(usedSession, id, pinFor(function), filterFor(function), current);
    const QSignalBlocker blocker(sourceBox);
    legacyOptions.clear();
    probeOptions.clear();
    sourceBox->clear();
    for (const auto& entry : list.entries) {
        sourceBox->addItem(entry.label);
        legacyOptions.push_back(entry.selection.source);
        probeOptions.push_back(entry.selection.probeId);
    }
    disconnectedProbe = list.disconnectedProbe;
    sourceBox->setCurrentIndex(list.selectedIndex);
}

void MultimeterPanel::applySettings(bool resetSource)
{
    auto settings = usedSession.multimeterSettings(id);
    if (!settings) {
        return;
    }
    bool rateOk = false;
    bool bwOk = false;
    settings->function = functionBox->currentData().toString().toStdString();
    settings->sample_rate = sampleRateField->text().toDouble(&rateOk);
    settings->bandwidth = parseOptionalNumber(bandwidthField->text(), bwOk);
    if (resetSource || settings->function == "resistance") {
        settings->source.reset();
        settings->probe_id.reset();
    } else {
        const auto selected = sourceBox->currentIndex();
        if (selected >= 0 && static_cast<std::size_t>(selected) < legacyOptions.size()) {
            const auto pos = static_cast<std::size_t>(selected);
            settings->source = legacyOptions[pos];
            settings->probe_id = probeOptions[pos];
        } else {
            settings->source.reset();
            settings->probe_id.reset();
        }
    }
    if (!rateOk || !bwOk) {
        lastError = "Enter valid numeric values";
        errorLabel->setText(lastError);
        refreshSettings();
        return;
    }
    const auto result = usedSession.execute(contracts::ConfigureMultimeter{.component_id = id, .settings = *settings});
    lastError = QString::fromStdString(result.message);
    errorLabel->setText(lastError);
    refreshSettings();
    refresh();
}

void MultimeterPanel::updateEnabledControls(const std::string& function)
{
    const bool isResistance = function == "resistance";
    couplingBox->setEnabled(!isResistance);
    sourceBox->setEnabled(!isResistance);
}

void MultimeterPanel::updateReading(const contracts::MultimeterSettings& settings,
                                    const instruments::MultimeterReading& reading)
{
    switch (reading.state) {
    case instruments::ReadingState::OverRange:
        readingLabel->setText("Over range");
        stateLabel->setText("Resistance exceeds measurable range");
        return;
    case instruments::ReadingState::Powered:
        readingLabel->setText("Circuit is powered");
        stateLabel->setText("Remove power before measuring resistance");
        return;
    case instruments::ReadingState::NoSignal:
        readingLabel->setText("No signal");
        stateLabel->setText(disconnectedProbe ? *disconnectedProbe + " is not connected" : QString());
        return;
    case instruments::ReadingState::Valid:
        break;
    }
    stateLabel->setText(disconnectedProbe ? *disconnectedProbe + " is not connected" : QString());
    std::optional<double> value;
    if (settings.function == "resistance") {
        value = reading.resistance;
    } else {
        const auto mode = couplingBox->currentData().toString();
        value = mode == "dc" ? reading.direct : (mode == "ac" ? reading.alternating : reading.total);
    }
    readingLabel->setText(value ? engineeringText(*value, unitFor(settings.function)) : "No signal");
}

}
