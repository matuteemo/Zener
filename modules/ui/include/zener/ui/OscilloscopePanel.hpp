#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/session/ISession.hpp>

#include <QWidget>

#include <array>
#include <optional>
#include <string>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTabWidget;
class QTimer;

namespace zener::ui {

class OscilloscopeScreen;
class RotaryKnob;
class SpectrumPlot;

class OscilloscopePanel : public QWidget {
    Q_OBJECT

public:
    OscilloscopePanel(session::ISession& session, std::string componentId, QWidget* parent = nullptr);
    ~OscilloscopePanel() override;

    const std::string& componentId() const;
    void refresh();
    void refreshSettings();
    void refreshSources();
    void refreshSpectra();

private:
    struct ChannelControls {
        RotaryKnob* voltsPerDivision{};
        RotaryKnob* position{};
        QLineEdit* bandwidth{};
        QComboBox* source{};
        QPushButton* visible{};
        QLabel* peakTag{};
        QLabel* peak{};
        std::vector<std::optional<contracts::ChannelSource>> legacyOptions{};
        std::vector<std::optional<std::string>> probeOptions{};
        std::optional<QString> disconnectedProbe{};
    };

    void buildLayout();
    void applyTheme();
    void connectControls();
    void applySettings();
    void scheduleLiveApply();
    void commitPendingSettings();
    void setDisplayHeld(bool held);
    void setChannelVisible(std::size_t index, bool visible);
    void setSpectrumDecibels(bool enabled);
    void setSpectrumSides(bool twoSided);
    void setSpectrumMagnitude(bool power);
    void loadChannel(std::size_t index, const contracts::OscilloscopeChannel& channel);
    bool readChannel(std::size_t index, contracts::OscilloscopeChannel& channel) const;
    bool readAllSettings(contracts::OscilloscopeSettings& settings) const;
    void updateDynamicKnobSteps(const contracts::OscilloscopeSettings& settings);
    void updateNotices(const contracts::OscilloscopeSettings& settings, const instruments::OscilloscopeView& view);
    void updateSpectrumInfo(const contracts::OscilloscopeSettings& settings, double sampleRate);
    void updateSpectrumLimits(const contracts::OscilloscopeSettings& settings);
    void updateSpectrumPeaks();
    void updateSpectrumPlot(const contracts::OscilloscopeSettings& settings);
    void updateCursorText();

    session::ISession& usedSession;
    std::string id;
    QTabWidget* displayTabs{};
    OscilloscopeScreen* screen{};
    SpectrumPlot* spectrumPlot{};
    std::array<ChannelControls, 2> channels{};
    std::array<QString, 2> channelUnits{"V", "V"};
    QComboBox* triggerChannel{};
    QComboBox* triggerSlope{};
    RotaryKnob* triggerLevel{};
    QComboBox* triggerMode{};
    RotaryKnob* secondsPerDivision{};
    RotaryKnob* delayKnob{};
    QLineEdit* verticalDivisions{};
    QLineEdit* sampleRateField{};
    QPushButton* holdButton{};
    QPushButton* cursorsButton{};
    QPushButton* spectrumButton{};
    QPushButton* spectrumSidesButton{};
    QPushButton* spectrumMagnitudeButton{};
    QPushButton* spectrumDbButton{};
    QPushButton* spectrumAntiAliasButton{};
    QPushButton* statsButton{};
    QComboBox* spectrumPoints{};
    QComboBox* spectrumOversampling{};
    QLabel* titleBadge{};
    QLabel* noticeLabel{};
    QLabel* rateNoticeLabel{};
    QLabel* errorLabel{};
    QLabel* cursorLabel{};
    QLabel* spectrumInfoLabel{};
    QLabel* spectrumLimitsLabel{};
    QLabel* spectrumWarningLabel{};
    QTimer* liveApplyTimer{};
    session::ChannelSpectra cachedSpectra{};
    instruments::SpectrumLimits lastViewLimits{};
    double lastEffectiveRate{0.0};
    bool displayHeld{false};
    bool applyingSettings{false};
    QString lastError;
};

}
