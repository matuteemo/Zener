#include <zener/ui/OscilloscopePanel.hpp>

#include "EngineeringText.hpp"
#include "InstrumentSources.hpp"

#include <zener/ui/OscilloscopeScreen.hpp>
#include <zener/ui/SpectrumPlot.hpp>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>

namespace zener::ui {

namespace {

constexpr std::array<std::int64_t, 7> pointChoices{4096, 8192, 16384, 32768, 65536, 131072, 262144};

QString formatMetrics(const std::optional<calc::Metrics>& metrics, const QString& unit)
{
    if (!metrics) {
        return "No signal";
    }
    QString text = "RMS " + engineeringText(metrics->rms, unit) + " · Vpp " + engineeringText(metrics->peakToPeak, unit) +
                   " · Mean " + engineeringText(metrics->mean, unit);
    if (metrics->frequency) {
        text += " · " + engineeringText(*metrics->frequency, "Hz");
    }
    if (metrics->period) {
        text += " (" + engineeringText(*metrics->period, "s") + ")";
    }
    return text;
}

QString formatPeak(const std::optional<calc::Spectrum>& spectrum, const QString& unit)
{
    if (!spectrum || !spectrum->highestPeak) {
        return "No peak";
    }
    return engineeringText(spectrum->highestPeak->amplitude, unit) + " at " +
           engineeringText(spectrum->highestPeak->frequency, "Hz");
}

QString unitOf(const std::optional<contracts::ChannelSource>& source)
{
    return source && !source->pin ? "A" : "V";
}

QString formatResolution(double resolution)
{
    return resolution < 1.0 ? QString::number(resolution, 'f', 2) + " Hz" : engineeringText(resolution, "Hz");
}

QString formatDuration(double duration)
{
    return duration >= 1.0 ? QString::number(duration, 'g', 2) + " s" : engineeringText(duration, "s");
}

}

OscilloscopePanel::OscilloscopePanel(session::ISession& session, std::string componentId, QWidget* parent)
    : QWidget(parent, Qt::Window)
    , usedSession(session)
    , id(std::move(componentId))
    , screen(new OscilloscopeScreen(this))
    , spectrumPlot(new SpectrumPlot(this))
    , triggerChannel(new QComboBox(this))
    , triggerSlope(new QComboBox(this))
    , triggerLevel(new QLineEdit(this))
    , triggerMode(new QComboBox(this))
    , secondsPerDivision(new QLineEdit(this))
    , delayField(new QLineEdit(this))
    , verticalDivisions(new QLineEdit(this))
    , sampleRateField(new QLineEdit(this))
    , spectrumEnabled(new QCheckBox("Spectrum", this))
    , spectrumPoints(new QComboBox(this))
    , cursorsEnabled(new QCheckBox("Cursors", this))
    , noticeLabel(new QLabel(this))
    , rateNoticeLabel(new QLabel(this))
    , errorLabel(new QLabel(this))
    , cursorLabel(new QLabel(this))
    , spectrumInfoLabel(new QLabel(this))
{
    setWindowTitle("Oscilloscope — " + QString::fromStdString(id));
    setAttribute(Qt::WA_DeleteOnClose);
    buildLayout();
    connectControls();
    refreshSources();
    refreshSettings();
    refresh();
    refreshSpectra();
}

OscilloscopePanel::~OscilloscopePanel() = default;

const std::string& OscilloscopePanel::componentId() const
{
    return id;
}

void OscilloscopePanel::buildLayout()
{
    noticeLabel->setObjectName("notice_label");
    rateNoticeLabel->setObjectName("rate_notice_label");
    errorLabel->setObjectName("error_label");
    errorLabel->setStyleSheet("color: #b4533c");
    cursorLabel->setObjectName("cursor_label");
    spectrumInfoLabel->setObjectName("spectrum_info_label");
    cursorsEnabled->setObjectName("cursors_enabled");
    spectrumEnabled->setObjectName("spectrum_enabled");
    spectrumPoints->setObjectName("spectrum_points");
    triggerChannel->setObjectName("trigger_channel");
    triggerSlope->setObjectName("trigger_slope");
    triggerLevel->setObjectName("trigger_level");
    triggerMode->setObjectName("trigger_mode");
    secondsPerDivision->setObjectName("seconds_per_division");
    delayField->setObjectName("delay");
    verticalDivisions->setObjectName("vertical_divisions");
    sampleRateField->setObjectName("sample_rate");

    triggerChannel->addItem("CH1", 1);
    triggerChannel->addItem("CH2", 2);
    triggerSlope->addItem("Rising", "rising");
    triggerSlope->addItem("Falling", "falling");
    triggerMode->addItem("Automatic", "automatic");
    triggerMode->addItem("Normal", "normal");
    for (const auto points : pointChoices) {
        spectrumPoints->addItem(QString::number(points), static_cast<qlonglong>(points));
    }

    auto* root = new QVBoxLayout(this);
    root->addWidget(screen, 2);

    auto* statusRow = new QHBoxLayout;
    statusRow->addWidget(cursorsEnabled);
    statusRow->addWidget(cursorLabel, 1);
    statusRow->addWidget(noticeLabel);
    root->addLayout(statusRow);
    root->addWidget(rateNoticeLabel);
    root->addWidget(errorLabel);

    auto* controls = new QGridLayout;
    for (std::size_t index = 0; index < channels.size(); ++index) {
        const auto prefix = QString("ch%1_").arg(index + 1);
        auto& ch = channels[index];
        ch.voltsPerDivision = new QLineEdit(this);
        ch.position = new QLineEdit(this);
        ch.bandwidth = new QLineEdit(this);
        ch.source = new QComboBox(this);
        ch.metrics = new QLabel(this);
        ch.peak = new QLabel(this);
        ch.voltsPerDivision->setObjectName(prefix + "volts_per_division");
        ch.position->setObjectName(prefix + "position");
        ch.bandwidth->setObjectName(prefix + "bandwidth");
        ch.source->setObjectName(prefix + "source");
        ch.metrics->setObjectName(prefix + "metrics_label");
        ch.peak->setObjectName(prefix + "peak_label");
        auto* box = new QGroupBox(QString("Channel %1").arg(index + 1), this);
        auto* form = new QFormLayout(box);
        form->addRow("V/div", ch.voltsPerDivision);
        form->addRow("Position (div)", ch.position);
        form->addRow("Bandwidth (Hz)", ch.bandwidth);
        form->addRow("Source", ch.source);
        form->addRow("Metrics", ch.metrics);
        form->addRow("Peak", ch.peak);
        controls->addWidget(box, 0, static_cast<int>(index));
    }

    auto* timebaseBox = new QGroupBox("Timebase & trigger", this);
    auto* timebaseForm = new QFormLayout(timebaseBox);
    timebaseForm->addRow("Time/div (s)", secondsPerDivision);
    timebaseForm->addRow("Delay (s)", delayField);
    timebaseForm->addRow("Vertical divisions", verticalDivisions);
    timebaseForm->addRow("Sample rate (S/s)", sampleRateField);
    timebaseForm->addRow("Trigger channel", triggerChannel);
    timebaseForm->addRow("Trigger slope", triggerSlope);
    timebaseForm->addRow("Trigger level", triggerLevel);
    timebaseForm->addRow("Trigger mode", triggerMode);
    controls->addWidget(timebaseBox, 0, 2);
    root->addLayout(controls);

    auto* spectrumRow = new QHBoxLayout;
    spectrumRow->addWidget(spectrumEnabled);
    spectrumRow->addWidget(new QLabel("Points", this));
    spectrumRow->addWidget(spectrumPoints);
    spectrumRow->addWidget(spectrumInfoLabel, 1);
    root->addLayout(spectrumRow);
    root->addWidget(spectrumPlot, 1);
}

void OscilloscopePanel::connectControls()
{
    const auto apply = [this] { applySettings(); };
    for (auto& ch : channels) {
        connect(ch.voltsPerDivision, &QLineEdit::editingFinished, this, apply);
        connect(ch.position, &QLineEdit::editingFinished, this, apply);
        connect(ch.bandwidth, &QLineEdit::editingFinished, this, apply);
        connect(ch.source, &QComboBox::activated, this, apply);
    }
    connect(triggerChannel, &QComboBox::activated, this, apply);
    connect(triggerSlope, &QComboBox::activated, this, apply);
    connect(triggerLevel, &QLineEdit::editingFinished, this, apply);
    connect(triggerMode, &QComboBox::activated, this, apply);
    connect(secondsPerDivision, &QLineEdit::editingFinished, this, apply);
    connect(delayField, &QLineEdit::editingFinished, this, apply);
    connect(verticalDivisions, &QLineEdit::editingFinished, this, apply);
    connect(sampleRateField, &QLineEdit::editingFinished, this, apply);
    connect(spectrumEnabled, &QCheckBox::toggled, this, apply);
    connect(spectrumPoints, &QComboBox::activated, this, apply);
    connect(cursorsEnabled, &QCheckBox::toggled, screen, &OscilloscopeScreen::setCursorsVisible);
    connect(screen, &OscilloscopeScreen::cursorsChanged, this, &OscilloscopePanel::updateCursorText);
}

void OscilloscopePanel::refresh()
{
    const auto settings = usedSession.oscilloscopeSettings(id);
    if (!settings) {
        return;
    }
    const auto columns = static_cast<std::size_t>(std::max(1, static_cast<int>(screen->plotArea().width())));
    const auto view = usedSession.oscilloscopeView(id, columns).value_or(instruments::OscilloscopeView{});
    screen->setSettings(*settings);
    screen->setView(view);
    channels[0].metrics->setText(formatMetrics(view.channels[0].metrics, unitOf(settings->channel_1.source)));
    channels[1].metrics->setText(formatMetrics(view.channels[1].metrics, unitOf(settings->channel_2.source)));
    updateNotices(*settings, view);
    updateSpectrumInfo(*settings, view.sampleRate > 0.0 ? view.sampleRate : settings->sample_rate);
    updateCursorText();
}

void OscilloscopePanel::refreshSettings()
{
    const auto settings = usedSession.oscilloscopeSettings(id);
    if (!settings) {
        return;
    }
    loadChannel(0, settings->channel_1);
    loadChannel(1, settings->channel_2);
    {
        const QSignalBlocker blockChannel(triggerChannel);
        const QSignalBlocker blockSlope(triggerSlope);
        const QSignalBlocker blockLevel(triggerLevel);
        const QSignalBlocker blockMode(triggerMode);
        const QSignalBlocker blockTime(secondsPerDivision);
        const QSignalBlocker blockDelay(delayField);
        const QSignalBlocker blockDivs(verticalDivisions);
        const QSignalBlocker blockRate(sampleRateField);
        const QSignalBlocker blockSpectrum(spectrumEnabled);
        const QSignalBlocker blockPoints(spectrumPoints);
        triggerChannel->setCurrentIndex(triggerChannel->findData(static_cast<int>(settings->trigger.channel)));
        triggerSlope->setCurrentIndex(triggerSlope->findData(QString::fromStdString(settings->trigger.slope)));
        triggerLevel->setText(formatNumber(settings->trigger.level));
        triggerMode->setCurrentIndex(triggerMode->findData(QString::fromStdString(settings->trigger.mode)));
        secondsPerDivision->setText(formatNumber(settings->seconds_per_division));
        delayField->setText(formatNumber(settings->delay));
        verticalDivisions->setText(QString::number(settings->vertical_divisions));
        sampleRateField->setText(formatNumber(settings->sample_rate));
        spectrumEnabled->setChecked(settings->spectrum.enabled);
        spectrumPoints->setCurrentIndex(spectrumPoints->findData(static_cast<qlonglong>(settings->spectrum.points)));
    }
    spectrumPlot->setVisible(settings->spectrum.enabled);
    screen->setSettings(*settings);
    updateSpectrumInfo(*settings, settings->sample_rate);
}

void OscilloscopePanel::refreshSources()
{
    const auto settings = usedSession.oscilloscopeSettings(id);
    const auto circuit = usedSession.circuit();
    const auto nets = usedSession.nets();
    const auto entries = instrumentSourceEntries(usedSession, SourceFilter::All);
    for (std::size_t index = 0; index < channels.size(); ++index) {
        auto& ch = channels[index];
        const QSignalBlocker blocker(ch.source);
        ch.options.clear();
        ch.source->clear();
        for (const auto& entry : entries) {
            ch.source->addItem(entry.label);
            ch.options.push_back(entry.source);
        }
        if (settings) {
            const auto& selected = index == 0 ? settings->channel_1.source : settings->channel_2.source;
            ch.source->setCurrentIndex(findSourceIndex(entries, circuit, nets, selected));
        }
    }
}

void OscilloscopePanel::refreshSpectra()
{
    const auto settings = usedSession.oscilloscopeSettings(id);
    if (!settings) {
        return;
    }
    const auto spectra = usedSession.oscilloscopeSpectra(id).value_or(session::ChannelSpectra{});
    const auto view = usedSession.oscilloscopeView(id, 1);
    const auto rate = view && view->sampleRate > 0.0 ? view->sampleRate : settings->sample_rate;
    spectrumPlot->setSpectra(spectra, rate);
    channels[0].peak->setText(formatPeak(spectra[0], unitOf(settings->channel_1.source)));
    channels[1].peak->setText(formatPeak(spectra[1], unitOf(settings->channel_2.source)));
    updateSpectrumInfo(*settings, rate);
}

void OscilloscopePanel::applySettings()
{
    auto settings = usedSession.oscilloscopeSettings(id);
    if (!settings) {
        return;
    }
    bool ok = true;
    ok = readChannel(0, settings->channel_1) && ok;
    ok = readChannel(1, settings->channel_2) && ok;
    bool fieldOk = false;
    settings->trigger.channel = triggerChannel->currentData().toLongLong();
    settings->trigger.slope = triggerSlope->currentData().toString().toStdString();
    settings->trigger.level = triggerLevel->text().toDouble(&fieldOk);
    ok = ok && fieldOk;
    settings->trigger.mode = triggerMode->currentData().toString().toStdString();
    settings->seconds_per_division = secondsPerDivision->text().toDouble(&fieldOk);
    ok = ok && fieldOk;
    settings->delay = delayField->text().toDouble(&fieldOk);
    ok = ok && fieldOk;
    settings->vertical_divisions = verticalDivisions->text().toLongLong(&fieldOk);
    ok = ok && fieldOk;
    settings->sample_rate = sampleRateField->text().toDouble(&fieldOk);
    ok = ok && fieldOk;
    settings->spectrum.enabled = spectrumEnabled->isChecked();
    settings->spectrum.points = spectrumPoints->currentData().toLongLong();
    if (!ok) {
        errorLabel->setText("Enter valid numeric values");
        refreshSettings();
        return;
    }
    const auto result = usedSession.execute(contracts::ConfigureOscilloscope{.component_id = id, .settings = *settings});
    lastError = QString::fromStdString(result.message);
    errorLabel->setText(lastError);
    refreshSettings();
    refresh();
    refreshSpectra();
}

void OscilloscopePanel::loadChannel(std::size_t index, const contracts::OscilloscopeChannel& channel)
{
    auto& ch = channels[index];
    const QSignalBlocker blockVolts(ch.voltsPerDivision);
    const QSignalBlocker blockPosition(ch.position);
    const QSignalBlocker blockBandwidth(ch.bandwidth);
    const QSignalBlocker blockSource(ch.source);
    ch.voltsPerDivision->setText(formatNumber(channel.volts_per_division));
    ch.position->setText(formatNumber(channel.position));
    ch.bandwidth->setText(formatOptionalNumber(channel.bandwidth));
    const auto current = std::ranges::find(ch.options, channel.source);
    ch.source->setCurrentIndex(current == ch.options.end() ? 0 : static_cast<int>(current - ch.options.begin()));
}

bool OscilloscopePanel::readChannel(std::size_t index, contracts::OscilloscopeChannel& channel) const
{
    const auto& ch = channels[index];
    bool voltsOk = false;
    bool posOk = false;
    bool bwOk = false;
    channel.volts_per_division = ch.voltsPerDivision->text().toDouble(&voltsOk);
    channel.position = ch.position->text().toDouble(&posOk);
    channel.bandwidth = parseOptionalNumber(ch.bandwidth->text(), bwOk);
    const auto selected = ch.source->currentIndex();
    channel.source = selected >= 0 && static_cast<std::size_t>(selected) < ch.options.size()
                         ? ch.options[static_cast<std::size_t>(selected)]
                         : std::nullopt;
    return voltsOk && posOk && bwOk;
}

void OscilloscopePanel::updateNotices(const contracts::OscilloscopeSettings& settings,
                                      const instruments::OscilloscopeView& view)
{
    QStringList notices;
    if (view.isIncomplete) {
        notices.append("Incomplete view");
    }
    if (!view.triggerTime) {
        notices.append("No trigger");
    }
    noticeLabel->setText(notices.join(" · "));
    rateNoticeLabel->setText(rateWarning(settings.sample_rate, view.sampleRate));
    errorLabel->setText(lastError);
}

void OscilloscopePanel::updateSpectrumInfo(const contracts::OscilloscopeSettings& settings, double sampleRate)
{
    const auto points = static_cast<double>(std::max<std::int64_t>(settings.spectrum.points, 1));
    const auto rate = sampleRate > 0.0 ? sampleRate : settings.sample_rate;
    QString text = "Δf: " + formatResolution(rate / points) + " · Signal: " + formatDuration(points / rate);
    if (const auto spectra = usedSession.oscilloscopeSpectra(id)) {
        for (const auto& spectrum : *spectra) {
            if (spectrum && spectrum->points < static_cast<std::size_t>(settings.spectrum.points)) {
                text += " · Using " + QString::number(spectrum->points) + " of " +
                        QString::number(settings.spectrum.points) + " points";
                break;
            }
        }
    }
    spectrumInfoLabel->setText(text);
}

void OscilloscopePanel::updateCursorText()
{
    cursorLabel->setText(screen->cursorReadoutText());
}

}
