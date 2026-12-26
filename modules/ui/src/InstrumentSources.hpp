#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/session/ISession.hpp>

#include <QString>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zener::ui {

enum class SourceFilter { All, Voltages, Currents, None };

struct SourceSelection {
    std::optional<contracts::ChannelSource> source{};
    std::optional<std::string> probeId{};
};

struct SourceEntry {
    QString label;
    SourceSelection selection{};
};

struct SourceList {
    std::vector<SourceEntry> entries{};
    int selectedIndex{0};
    std::optional<QString> disconnectedProbe{};
};

SourceList instrumentSourceList(const session::ISession& session, const std::string& instrumentId,
                                std::string_view pinName, SourceFilter filter, const SourceSelection& current);
QString channelUnitOf(const contracts::Circuit& circuit, const SourceSelection& selection);
QString formatNumber(double value);
QString formatOptionalNumber(const std::optional<double>& value);
std::optional<double> parseOptionalNumber(const QString& text, bool& ok);
QString instrumentTitle(const session::ISession& session, const QString& kind, const std::string& id);
QString rateWarning(double requestedRate, double effectiveRate);

}
