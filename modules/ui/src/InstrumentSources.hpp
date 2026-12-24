#pragma once

#include <zener/contracts/Formats.hpp>
#include <zener/session/ISession.hpp>

#include <QString>

#include <optional>
#include <string>
#include <vector>

namespace zener::ui {

enum class SourceFilter { All, Voltages, Currents };

struct SourceEntry {
    QString label;
    std::optional<contracts::ChannelSource> source{};
};

std::vector<SourceEntry> instrumentSourceEntries(const session::ISession& session, SourceFilter filter);
int findSourceIndex(const std::vector<SourceEntry>& entries, const contracts::Circuit& circuit,
                    const contracts::CircuitNets& nets, const std::optional<contracts::ChannelSource>& source);
QString formatNumber(double value);
QString formatOptionalNumber(const std::optional<double>& value);
std::optional<double> parseOptionalNumber(const QString& text, bool& ok);
QString instrumentTitle(const session::ISession& session, const QString& kind, const std::string& id);
QString rateWarning(double requestedRate, double effectiveRate);

}
