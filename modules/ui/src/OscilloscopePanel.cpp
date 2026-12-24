#include <zener/ui/OscilloscopePanel.hpp>

#include "EngineeringText.hpp"
#include "InstrumentSources.hpp"

#include <zener/ui/OscilloscopeScreen.hpp>
#include <zener/ui/RotaryKnob.hpp>
#include <zener/ui/SpectrumPlot.hpp>

#include <QComboBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>

namespace zener::ui {

namespace {

constexpr std::array<std::int64_t, 7> pointChoices{4096, 8192, 16384, 32768, 65536, 131072, 262144};
constexpr int liveCoalesceMs = 16;
constexpr QColor ch1Accent(0x5b, 0x9b, 0xd5);
constexpr QColor ch2Accent(0xd1, 0x94, 0x4c);
constexpr QColor timebaseAccent(0x7b, 0x9e, 0x93);
constexpr QColor triggerAccent(0xb0, 0x9a, 0x5b);

QString formatPeak(const std::optional<calc::Spectrum>& spectrum, const QString& unit, const SpectrumPlot& plot)
{
    if (!spectrum || !spectrum->highestPeak) {
        return "No peak";
    }
    return plot.formatMagnitude(spectrum->highestPeak->amplitude, unit) + " at " +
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

QFont monospaceFont(double pointSize)
{
    auto font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSizeF(pointSize);
    return font;
}

QPushButton* makeToggleButton(const QString& text, const QString& objectName, QWidget* parent)
{
    auto* button = new QPushButton(text, parent);
    button->setObjectName(objectName);
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

QFrame* makeDeckCard(const QString& heading, const QColor& accent, QWidget* parent, QVBoxLayout*& bodyLayout)
{
    auto* card = new QFrame(parent);
    card->setObjectName("deck_card");
    auto* layout = new QVBoxLayout(card);
    layout->setContentsMargins(10, 8, 10, 10);
    layout->setSpacing(6);

    auto* title = new QLabel(heading, card);
    title->setStyleSheet(QString("color: %1; font-weight: 600; font-size: 11px; letter-spacing: 0.5px; "
                                 "border: none; background: transparent;")
                             .arg(accent.name()));
    layout->addWidget(title);

    bodyLayout = new QVBoxLayout;
    bodyLayout->setSpacing(6);
    layout->addLayout(bodyLayout);
    return card;
}

}

OscilloscopePanel::OscilloscopePanel(session::ISession& session, std::string componentId, QWidget* parent)
    : QWidget(parent, Qt::Window)
    , usedSession(session)
    , id(std::move(componentId))
    , displayTabs(new QTabWidget(this))
    , screen(new OscilloscopeScreen(this))
    , spectrumPlot(new SpectrumPlot(this))
    , triggerChannel(new QComboBox(this))
    , triggerSlope(new QComboBox(this))
    , triggerLevel(new RotaryKnob({.label = "Level",
                                   .unit = "V",
                                   .scale = RotaryKnob::Scale::Linear,
                                   .minimum = -1e4,
                                   .maximum = 1e4,
                                   .defaultValue = 0.0,
                                   .step = 0.1,
                                   .accentColor = triggerAccent},
                                  this))
    , triggerMode(new QComboBox(this))
    , secondsPerDivision(new RotaryKnob({.label = "Time/div",
                                         .unit = "s",
                                         .scale = RotaryKnob::Scale::Decade125,
                                         .minimum = 1e-6,
                                         .maximum = 0.5,
                                         .defaultValue = 1e-3,
                                         .step = 1e-4,
                                         .accentColor = timebaseAccent},
                                        this))
    , delayKnob(new RotaryKnob({.label = "Delay",
                                .unit = "s",
                                .scale = RotaryKnob::Scale::Linear,
                                .minimum = -5.0,
                                .maximum = 5.0,
                                .defaultValue = 0.0,
                                .step = 1e-4,
                                .accentColor = timebaseAccent},
                               this))
    , verticalDivisions(new QLineEdit(this))
    , sampleRateField(new QLineEdit(this))
    , holdButton(makeToggleButton("Hold", "display_hold", this))
    , cursorsButton(makeToggleButton("Cursors", "cursors_enabled", this))
    , spectrumButton(makeToggleButton("Enable FFT", "spectrum_enabled", this))
    , spectrumDbButton(makeToggleButton("dB", "spectrum_db_scale", this))
    , statsButton(makeToggleButton("Stats", "stats_enabled", this))
    , spectrumPoints(new QComboBox(this))
    , titleBadge(new QLabel(this))
    , noticeLabel(new QLabel(this))
    , rateNoticeLabel(new QLabel(this))
    , errorLabel(new QLabel(this))
    , cursorLabel(new QLabel(this))
    , spectrumInfoLabel(new QLabel(this))
    , liveApplyTimer(new QTimer(this))
{
    setAttribute(Qt::WA_DeleteOnClose);
    liveApplyTimer->setSingleShot(true);
    liveApplyTimer->setInterval(liveCoalesceMs);
    buildLayout();
    applyTheme();
    connectControls();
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
    setObjectName("oscilloscope_panel");
    displayTabs->setObjectName("display_tabs");
    noticeLabel->setObjectName("notice_label");
    rateNoticeLabel->setObjectName("rate_notice_label");
    errorLabel->setObjectName("error_label");
    cursorLabel->setObjectName("cursor_label");
    spectrumInfoLabel->setObjectName("spectrum_info_label");
    spectrumPoints->setObjectName("spectrum_points");
    triggerChannel->setObjectName("trigger_channel");
    triggerSlope->setObjectName("trigger_slope");
    triggerLevel->setObjectName("trigger_level");
    triggerMode->setObjectName("trigger_mode");
    secondsPerDivision->setObjectName("seconds_per_division");
    delayKnob->setObjectName("delay");
    verticalDivisions->setObjectName("vertical_divisions");
    sampleRateField->setObjectName("sample_rate");

    statsButton->setChecked(true);
    cursorLabel->setFont(monospaceFont(8.5));
    spectrumInfoLabel->setFont(monospaceFont(8.5));
    verticalDivisions->setFont(monospaceFont(8.5));
    sampleRateField->setFont(monospaceFont(8.5));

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
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    auto* headerBar = new QHBoxLayout;
    headerBar->setSpacing(6);
    titleBadge->setObjectName("title_badge");
    titleBadge->setFont(monospaceFont(9.5));
    headerBar->addWidget(titleBadge);
    headerBar->addSpacing(8);
    headerBar->addWidget(holdButton);
    headerBar->addWidget(cursorsButton);
    headerBar->addWidget(statsButton);
    headerBar->addStretch(1);
    headerBar->addWidget(noticeLabel);
    root->addLayout(headerBar);

    auto* mainSplit = new QHBoxLayout;
    mainSplit->setSpacing(10);

    auto* displayColumn = new QVBoxLayout;
    displayColumn->setSpacing(6);

    auto* oscTab = new QWidget(displayTabs);
    auto* oscLayout = new QVBoxLayout(oscTab);
    oscLayout->setContentsMargins(6, 6, 6, 4);
    oscLayout->setSpacing(4);
    oscLayout->addWidget(screen, 1);
    oscLayout->addWidget(cursorLabel);
    displayTabs->addTab(oscTab, "Oscilloscope");

    auto* fftTab = new QWidget(displayTabs);
    auto* fftLayout = new QVBoxLayout(fftTab);
    fftLayout->setContentsMargins(6, 6, 6, 4);
    fftLayout->setSpacing(6);

    auto* spectrumRow = new QHBoxLayout;
    spectrumRow->setSpacing(8);
    spectrumRow->addWidget(spectrumButton);
    spectrumRow->addWidget(spectrumDbButton);
    spectrumRow->addWidget(new QLabel("Points", fftTab));
    spectrumRow->addWidget(spectrumPoints);
    spectrumRow->addWidget(spectrumInfoLabel, 1);
    fftLayout->addLayout(spectrumRow);
    fftLayout->addWidget(spectrumPlot, 1);

    auto* peakRow = new QHBoxLayout;
    peakRow->setSpacing(12);
    for (std::size_t index = 0; index < channels.size(); ++index) {
        const auto prefix = QString("ch%1_").arg(index + 1);
        auto& ch = channels[index];
        const auto accent = index == 0 ? ch1Accent : ch2Accent;
        ch.voltsPerDivision = new RotaryKnob({.label = "V/div",
                                              .unit = "V",
                                              .scale = RotaryKnob::Scale::Decade125,
                                              .minimum = 1e-4,
                                              .maximum = 1e3,
                                              .defaultValue = 1.0,
                                              .step = 0.1,
                                              .accentColor = accent},
                                             this);
        ch.position = new RotaryKnob({.label = "Position",
                                      .unit = "div",
                                      .scale = RotaryKnob::Scale::Linear,
                                      .minimum = -16.0,
                                      .maximum = 16.0,
                                      .defaultValue = 0.0,
                                      .step = 0.25,
                                      .accentColor = accent},
                                     this);
        ch.bandwidth = new QLineEdit(this);
        ch.bandwidth->setFont(monospaceFont(8.5));
        ch.bandwidth->setPlaceholderText("Full");
        ch.source = new QComboBox(this);
        ch.peak = new QLabel(fftTab);
        ch.peak->setFont(monospaceFont(8.5));
        ch.voltsPerDivision->setObjectName(prefix + "volts_per_division");
        ch.position->setObjectName(prefix + "position");
        ch.bandwidth->setObjectName(prefix + "bandwidth");
        ch.source->setObjectName(prefix + "source");
        ch.peak->setObjectName(prefix + "peak_label");
        auto* peakTag = new QLabel(QString("CH%1 Peak:").arg(index + 1), fftTab);
        peakTag->setStyleSheet(QString("color: %1; font-weight: 600;").arg(accent.name()));
        peakRow->addWidget(peakTag);
        peakRow->addWidget(ch.peak, 1);
    }
    fftLayout->addLayout(peakRow);
    displayTabs->addTab(fftTab, "FFT");

    displayColumn->addWidget(displayTabs, 1);
    displayColumn->addWidget(rateNoticeLabel);
    displayColumn->addWidget(errorLabel);
    mainSplit->addLayout(displayColumn, 7);

    auto* controlDeck = new QVBoxLayout;
    controlDeck->setSpacing(8);

    QVBoxLayout* timebaseBody = nullptr;
    auto* timebaseCard = makeDeckCard("HORIZONTAL / TIMEBASE", timebaseAccent, this, timebaseBody);
    auto* tbKnobs = new QHBoxLayout;
    tbKnobs->addWidget(secondsPerDivision);
    tbKnobs->addWidget(delayKnob);
    timebaseBody->addLayout(tbKnobs);
    controlDeck->addWidget(timebaseCard);

    QVBoxLayout* triggerBody = nullptr;
    auto* triggerCard = makeDeckCard("TRIGGER", triggerAccent, this, triggerBody);
    auto* trigSplit = new QHBoxLayout;
    trigSplit->addWidget(triggerLevel);
    auto* trigForm = new QFormLayout;
    trigForm->setSpacing(4);
    trigForm->addRow("Src", triggerChannel);
    trigForm->addRow("Slope", triggerSlope);
    trigForm->addRow("Mode", triggerMode);
    trigSplit->addLayout(trigForm, 1);
    triggerBody->addLayout(trigSplit);
    controlDeck->addWidget(triggerCard);

    auto* channelGrid = new QHBoxLayout;
    channelGrid->setSpacing(8);
    for (std::size_t index = 0; index < channels.size(); ++index) {
        auto& ch = channels[index];
        const auto accent = index == 0 ? ch1Accent : ch2Accent;
        QVBoxLayout* chBody = nullptr;
        auto* chCard = makeDeckCard(QString("CHANNEL %1").arg(index + 1), accent, this, chBody);
        auto* knobsRow = new QHBoxLayout;
        knobsRow->addWidget(ch.voltsPerDivision);
        knobsRow->addWidget(ch.position);
        chBody->addLayout(knobsRow);
        auto* chForm = new QFormLayout;
        chForm->setSpacing(4);
        chForm->addRow("Src", ch.source);
        chForm->addRow("BW", ch.bandwidth);
        chBody->addLayout(chForm);
        channelGrid->addWidget(chCard);
    }
    controlDeck->addLayout(channelGrid);

    QVBoxLayout* acqBody = nullptr;
    auto* acqCard = makeDeckCard("ACQUISITION", QColor(0x8e, 0x9a, 0xa6), this, acqBody);
    auto* acqRow = new QGridLayout;
    acqRow->setHorizontalSpacing(8);
    acqRow->setVerticalSpacing(4);
    acqRow->addWidget(new QLabel("Divs", this), 0, 0);
    acqRow->addWidget(verticalDivisions, 0, 1);
    acqRow->addWidget(new QLabel("Rate (S/s)", this), 0, 2);
    acqRow->addWidget(sampleRateField, 0, 3);
    acqBody->addLayout(acqRow);
    controlDeck->addWidget(acqCard);

    controlDeck->addStretch(1);
    mainSplit->addLayout(controlDeck, 3);
    root->addLayout(mainSplit, 1);
}

void OscilloscopePanel::applyTheme()
{
    setStyleSheet(
        "QWidget#oscilloscope_panel { background: #222529; color: #d5dde5; }"
        "QFrame#deck_card { background: #2b3036; border-top: 1px solid #3c434d; border-left: 1px solid #343b44; "
        "border-right: 1px solid #191d22; border-bottom: 1px solid #14171b; border-radius: 6px; }"
        "QLabel { color: #b8c2cc; background: transparent; }"
        "QLabel#title_badge { color: #e2e8ee; font-weight: 700; padding: 2px 8px; background: #181b1f; "
        "border: 1px solid #363e48; border-radius: 4px; }"
        "QLabel#notice_label { color: #d4a65a; font-weight: 600; }"
        "QLabel#rate_notice_label { color: #cfa25c; }"
        "QLabel#error_label { color: #d46a55; font-weight: 600; }"
        "QPushButton { background: #2b3036; color: #c4ced8; border-top: 1px solid #3d444e; "
        "border-left: 1px solid #353c45; border-right: 1px solid #181c21; border-bottom: 1px solid #14171b; "
        "border-radius: 4px; padding: 4px 10px; font-weight: 600; }"
        "QPushButton:hover { background: #333941; }"
        "QPushButton:checked { background: #293a4b; border: 1px solid #5b9bd5; color: #e2ebf4; }"
        "QPushButton#display_hold:checked { background: #463721; border: 1px solid #c89a4b; color: #ecd092; }"
        "QComboBox, QLineEdit { background: #181b1f; color: #dce4ec; border: 1px solid #363e48; "
        "border-radius: 3px; padding: 3px 6px; }"
        "QComboBox:focus, QLineEdit:focus { border: 1px solid #5b9bd5; }"
        "QComboBox QAbstractItemView { background: #1c2026; color: #dce4ec; selection-background-color: #2f4357; }"
        "QTabWidget#display_tabs::pane { background: #25292e; border: 1px solid #353c45; border-radius: 4px; top: -1px; }"
        "QTabWidget#display_tabs QTabBar::tab { background: #2b3036; color: #9aa6b2; border: 1px solid #353c45; "
        "border-bottom: none; border-top-left-radius: 4px; border-top-right-radius: 4px; padding: 5px 14px; "
        "margin-right: 3px; font-weight: 600; }"
        "QTabWidget#display_tabs QTabBar::tab:hover { background: #333941; color: #dce4ec; }"
        "QTabWidget#display_tabs QTabBar::tab:selected { background: #25292e; color: #e2e8ee; "
        "border-top: 2px solid #5b9bd5; border-bottom: 1px solid #25292e; }");
}

void OscilloscopePanel::connectControls()
{
    const auto apply = [this] { commitPendingSettings(); };
    const auto live = [this] { scheduleLiveApply(); };
    const auto invalidKnob = [this](const QString&) {
        lastError = "Enter valid numeric values";
        errorLabel->setText(lastError);
    };

    for (auto& ch : channels) {
        connect(ch.voltsPerDivision, &RotaryKnob::valueChanged, this, live);
        connect(ch.voltsPerDivision, &RotaryKnob::valueCommitted, this, apply);
        connect(ch.voltsPerDivision, &RotaryKnob::invalidInput, this, invalidKnob);
        connect(ch.position, &RotaryKnob::valueChanged, this, live);
        connect(ch.position, &RotaryKnob::valueCommitted, this, apply);
        connect(ch.position, &RotaryKnob::invalidInput, this, invalidKnob);
        connect(ch.bandwidth, &QLineEdit::editingFinished, this, apply);
        connect(ch.source, &QComboBox::activated, this, apply);
    }

    connect(triggerChannel, &QComboBox::activated, this, apply);
    connect(triggerSlope, &QComboBox::activated, this, apply);
    connect(triggerLevel, &RotaryKnob::valueChanged, this, live);
    connect(triggerLevel, &RotaryKnob::valueCommitted, this, apply);
    connect(triggerLevel, &RotaryKnob::invalidInput, this, invalidKnob);
    connect(triggerMode, &QComboBox::activated, this, apply);

    connect(secondsPerDivision, &RotaryKnob::valueChanged, this, live);
    connect(secondsPerDivision, &RotaryKnob::valueCommitted, this, apply);
    connect(secondsPerDivision, &RotaryKnob::invalidInput, this, invalidKnob);
    connect(delayKnob, &RotaryKnob::valueChanged, this, live);
    connect(delayKnob, &RotaryKnob::valueCommitted, this, apply);
    connect(delayKnob, &RotaryKnob::invalidInput, this, invalidKnob);

    connect(verticalDivisions, &QLineEdit::editingFinished, this, apply);
    connect(sampleRateField, &QLineEdit::editingFinished, this, apply);
    connect(spectrumButton, &QPushButton::toggled, this, apply);
    connect(spectrumPoints, &QComboBox::activated, this, apply);

    connect(holdButton, &QPushButton::toggled, this, &OscilloscopePanel::setDisplayHeld);
    connect(spectrumDbButton, &QPushButton::toggled, this, &OscilloscopePanel::setSpectrumDecibels);
    connect(displayTabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (index == 1 && !spectrumButton->isChecked()) {
            spectrumButton->setChecked(true);
        }
    });
    connect(statsButton, &QPushButton::toggled, screen, &OscilloscopeScreen::setStatsVisible);
    connect(cursorsButton, &QPushButton::toggled, screen, &OscilloscopeScreen::setCursorsVisible);
    connect(screen, &OscilloscopeScreen::cursorsChanged, this, &OscilloscopePanel::updateCursorText);
    connect(liveApplyTimer, &QTimer::timeout, this, &OscilloscopePanel::commitPendingSettings);
}

void OscilloscopePanel::refresh()
{
    const auto settings = usedSession.oscilloscopeSettings(id);
    if (!settings) {
        return;
    }
    if (displayHeld) {
        errorLabel->setText(lastError);
        updateCursorText();
        return;
    }
    const auto columns = static_cast<std::size_t>(std::max(1, static_cast<int>(screen->plotArea().width())));
    const auto view = usedSession.oscilloscopeView(id, columns).value_or(instruments::OscilloscopeView{});
    lastEffectiveRate = view.sampleRate;
    screen->setSettings(*settings);
    screen->setView(view);
    updateNotices(*settings, view);
    updateSpectrumInfo(*settings, view.sampleRate > 0.0 ? view.sampleRate : settings->sample_rate);
    updateCursorText();
}

void OscilloscopePanel::refreshSettings()
{
    if (applyingSettings) {
        return;
    }
    const auto settings = usedSession.oscilloscopeSettings(id);
    if (!settings) {
        return;
    }
    refreshSources();
    loadChannel(0, settings->channel_1);
    loadChannel(1, settings->channel_2);
    {
        const QSignalBlocker blockChannel(triggerChannel);
        const QSignalBlocker blockSlope(triggerSlope);
        const QSignalBlocker blockLevel(triggerLevel);
        const QSignalBlocker blockMode(triggerMode);
        const QSignalBlocker blockTime(secondsPerDivision);
        const QSignalBlocker blockDelay(delayKnob);
        const QSignalBlocker blockDivs(verticalDivisions);
        const QSignalBlocker blockRate(sampleRateField);
        const QSignalBlocker blockSpectrum(spectrumButton);
        const QSignalBlocker blockPoints(spectrumPoints);
        triggerChannel->setCurrentIndex(triggerChannel->findData(static_cast<int>(settings->trigger.channel)));
        triggerSlope->setCurrentIndex(triggerSlope->findData(QString::fromStdString(settings->trigger.slope)));
        triggerLevel->setValue(settings->trigger.level);
        triggerMode->setCurrentIndex(triggerMode->findData(QString::fromStdString(settings->trigger.mode)));
        secondsPerDivision->setValue(settings->seconds_per_division);
        delayKnob->setValue(settings->delay);
        verticalDivisions->setText(QString::number(settings->vertical_divisions));
        sampleRateField->setText(formatNumber(settings->sample_rate));
        spectrumButton->setChecked(settings->spectrum.enabled);
        spectrumPoints->setCurrentIndex(spectrumPoints->findData(static_cast<qlonglong>(settings->spectrum.points)));
    }
    channelUnits[0] = unitOf(settings->channel_1.source);
    channelUnits[1] = unitOf(settings->channel_2.source);
    updateDynamicKnobSteps(*settings);
    screen->setSettings(*settings);
    updateSpectrumInfo(*settings, lastEffectiveRate > 0.0 ? lastEffectiveRate : settings->sample_rate);
    updateSpectrumPeaks();
}

void OscilloscopePanel::refreshSources()
{
    const auto title = instrumentTitle(usedSession, "Oscilloscope", id);
    setWindowTitle(title);
    titleBadge->setText(title);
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
    if (displayHeld) {
        return;
    }
    const auto settings = usedSession.oscilloscopeSettings(id);
    if (!settings) {
        return;
    }
    cachedSpectra = usedSession.oscilloscopeSpectra(id).value_or(session::ChannelSpectra{});
    channelUnits[0] = unitOf(settings->channel_1.source);
    channelUnits[1] = unitOf(settings->channel_2.source);
    const auto rate = lastEffectiveRate > 0.0 ? lastEffectiveRate : settings->sample_rate;
    spectrumPlot->setSpectra(cachedSpectra, rate);
    updateSpectrumPeaks();
    updateSpectrumInfo(*settings, rate);
}

void OscilloscopePanel::scheduleLiveApply()
{
    if (auto settings = usedSession.oscilloscopeSettings(id)) {
        if (readAllSettings(*settings)) {
            updateDynamicKnobSteps(*settings);
            screen->setSettings(*settings);
        }
    }
    if (!liveApplyTimer->isActive()) {
        liveApplyTimer->start();
    }
}

void OscilloscopePanel::commitPendingSettings()
{
    liveApplyTimer->stop();
    applySettings();
}

void OscilloscopePanel::setDisplayHeld(bool held)
{
    if (displayHeld == held) {
        return;
    }
    displayHeld = held;
    screen->setDisplayHeld(held);
    if (!displayHeld) {
        refresh();
        refreshSpectra();
    }
}

void OscilloscopePanel::setSpectrumDecibels(bool enabled)
{
    spectrumPlot->setScale(enabled ? SpectrumPlot::Scale::Decibels : SpectrumPlot::Scale::Linear);
    updateSpectrumPeaks();
}

void OscilloscopePanel::applySettings()
{
    auto settings = usedSession.oscilloscopeSettings(id);
    if (!settings) {
        return;
    }
    if (!readAllSettings(*settings)) {
        lastError = "Enter valid numeric values";
        errorLabel->setText(lastError);
        refreshSettings();
        return;
    }
    applyingSettings = true;
    const auto result = usedSession.execute(contracts::ConfigureOscilloscope{.component_id = id, .settings = *settings});
    applyingSettings = false;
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
    ch.voltsPerDivision->setUnit(unitOf(channel.source));
    ch.voltsPerDivision->setValue(channel.volts_per_division);
    ch.position->setValue(channel.position);
    ch.bandwidth->setText(formatOptionalNumber(channel.bandwidth));
}

bool OscilloscopePanel::readChannel(std::size_t index, contracts::OscilloscopeChannel& channel) const
{
    const auto& ch = channels[index];
    bool bwOk = false;
    channel.volts_per_division = ch.voltsPerDivision->value();
    channel.position = ch.position->value();
    channel.bandwidth = parseOptionalNumber(ch.bandwidth->text(), bwOk);
    const auto selected = ch.source->currentIndex();
    channel.source = selected >= 0 && static_cast<std::size_t>(selected) < ch.options.size()
                         ? ch.options[static_cast<std::size_t>(selected)]
                         : std::nullopt;
    return bwOk;
}

bool OscilloscopePanel::readAllSettings(contracts::OscilloscopeSettings& settings) const
{
    bool ok = true;
    ok = readChannel(0, settings.channel_1) && ok;
    ok = readChannel(1, settings.channel_2) && ok;
    bool fieldOk = false;
    settings.trigger.channel = triggerChannel->currentData().toLongLong();
    settings.trigger.slope = triggerSlope->currentData().toString().toStdString();
    settings.trigger.level = triggerLevel->value();
    settings.trigger.mode = triggerMode->currentData().toString().toStdString();
    settings.seconds_per_division = secondsPerDivision->value();
    settings.delay = delayKnob->value();
    settings.vertical_divisions = verticalDivisions->text().toLongLong(&fieldOk);
    ok = ok && fieldOk;
    settings.sample_rate = sampleRateField->text().toDouble(&fieldOk);
    ok = ok && fieldOk;
    settings.spectrum.enabled = spectrumButton->isChecked();
    settings.spectrum.points = spectrumPoints->currentData().toLongLong();
    return ok;
}

void OscilloscopePanel::updateDynamicKnobSteps(const contracts::OscilloscopeSettings& settings)
{
    const auto& trigCh = settings.trigger.channel == 2 ? settings.channel_2 : settings.channel_1;
    triggerLevel->setUnit(unitOf(trigCh.source));
    triggerLevel->setStep(std::max(1e-6, trigCh.volts_per_division * 0.1));
    delayKnob->setStep(std::max(1e-9, settings.seconds_per_division * 0.1));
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
    for (const auto& spectrum : cachedSpectra) {
        if (spectrum && spectrum->points < static_cast<std::size_t>(settings.spectrum.points)) {
            text += " · Using " + QString::number(spectrum->points) + " of " +
                    QString::number(settings.spectrum.points) + " points";
            break;
        }
    }
    spectrumInfoLabel->setText(text);
}

void OscilloscopePanel::updateSpectrumPeaks()
{
    channels[0].peak->setText(formatPeak(cachedSpectra[0], channelUnits[0], *spectrumPlot));
    channels[1].peak->setText(formatPeak(cachedSpectra[1], channelUnits[1], *spectrumPlot));
}

void OscilloscopePanel::updateCursorText()
{
    cursorLabel->setText(screen->cursorReadoutText());
}

}
