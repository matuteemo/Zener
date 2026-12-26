#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/session/ISession.hpp>

#include <QWidget>

#include <optional>
#include <string>
#include <vector>

class QComboBox;
class QLabel;
class QLineEdit;

namespace zener::ui {

class MultimeterPanel : public QWidget {
    Q_OBJECT

public:
    MultimeterPanel(session::ISession& session, std::string componentId, QWidget* parent = nullptr);
    ~MultimeterPanel() override;

    const std::string& componentId() const;
    void refresh();
    void refreshSettings();
    void refreshSources();

private:
    void buildLayout();
    void connectControls();
    void applySettings(bool resetSource);
    void updateEnabledControls(const std::string& function);
    void updateReading(const contracts::MultimeterSettings& settings, const instruments::MultimeterReading& reading);

    session::ISession& usedSession;
    std::string id;
    QComboBox* functionBox{};
    QComboBox* couplingBox{};
    QComboBox* sourceBox{};
    QLineEdit* sampleRateField{};
    QLineEdit* bandwidthField{};
    QLabel* readingLabel{};
    QLabel* stateLabel{};
    QLabel* rateNoticeLabel{};
    QLabel* errorLabel{};
    std::vector<std::optional<contracts::ChannelSource>> legacyOptions{};
    std::vector<std::optional<std::string>> probeOptions{};
    std::optional<QString> disconnectedProbe{};
    QString lastError;
};

}
