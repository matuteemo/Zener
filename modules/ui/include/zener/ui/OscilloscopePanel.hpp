#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/session/ISession.hpp>

#include <QWidget>

#include <array>
#include <optional>
#include <string>
#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;

namespace zener::ui {

class OscilloscopeScreen;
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
        QLineEdit* voltsPerDivision{};
        QLineEdit* position{};
        QLineEdit* bandwidth{};
        QComboBox* source{};
        QLabel* metrics{};
        QLabel* peak{};
        std::vector<std::optional<contracts::ChannelSource>> options{};
    };

    void buildLayout();
    void connectControls();
    void applySettings();
    void loadChannel(std::size_t index, const contracts::OscilloscopeChannel& channel);
    bool readChannel(std::size_t index, contracts::OscilloscopeChannel& channel) const;
    void updateNotices(const contracts::OscilloscopeSettings& settings, const instruments::OscilloscopeView& view);
    void updateSpectrumInfo(const contracts::OscilloscopeSettings& settings, double sampleRate);
    void updateCursorText();

    session::ISession& usedSession;
    std::string id;
    OscilloscopeScreen* screen{};
    SpectrumPlot* spectrumPlot{};
    std::array<ChannelControls, 2> channels{};
    QComboBox* triggerChannel{};
    QComboBox* triggerSlope{};
    QLineEdit* triggerLevel{};
    QComboBox* triggerMode{};
    QLineEdit* secondsPerDivision{};
    QLineEdit* delayField{};
    QLineEdit* verticalDivisions{};
    QLineEdit* sampleRateField{};
    QCheckBox* spectrumEnabled{};
    QComboBox* spectrumPoints{};
    QCheckBox* cursorsEnabled{};
    QLabel* noticeLabel{};
    QLabel* rateNoticeLabel{};
    QLabel* errorLabel{};
    QLabel* cursorLabel{};
    QLabel* spectrumInfoLabel{};
    QString lastError;
};

}
