#include <zener/sim/ipc/ControlProtocol.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <string>
#include <type_traits>
#include <variant>

namespace {

using zener::sim::ipc::Channel;
using zener::sim::ipc::ChannelTable;
using zener::sim::ipc::ControlMessage;
using zener::sim::ipc::decode;
using zener::sim::ipc::encode;
using zener::sim::ipc::Error;
using zener::sim::ipc::InvalidMessage;
using zener::sim::ipc::Mode;
using zener::sim::ipc::Pause;
using zener::sim::ipc::ProtocolMismatch;
using zener::sim::ipc::protocolVersion;
using zener::sim::ipc::Resume;
using zener::sim::ipc::SetInput;
using zener::sim::ipc::Start;
using zener::sim::ipc::Stop;

static_assert(protocolVersion == 2U);

template <typename Message, std::size_t Index = 0>
constexpr std::size_t alternativeOf()
{
    if constexpr (std::is_same_v<std::variant_alternative_t<Index, ControlMessage>, Message>) {
        return Index;
    } else {
        return alternativeOf<Message, Index + 1>();
    }
}

ControlMessage roundTrip(const ControlMessage& message)
{
    return decode(encode(message));
}

TEST(ControlProtocolTests, StartRoundTripsWithItsNetlist)
{
    const Start start{{"* divider", "V1 in 0 1", "R1 in out 1k", ".end"}};

    const auto decoded = roundTrip(start);

    const auto* message = std::get_if<Start>(&decoded);
    ASSERT_NE(message, nullptr);
    EXPECT_EQ(*message, start);
}

TEST(ControlProtocolTests, StartRoundTripsItsChannelsAndMode)
{
    const Start start{{"* divider", "V1 in 0 1", "R1 in out 1k", ".end"}, {"out", "v1#branch"}, Mode::RealTime};

    const auto decoded = roundTrip(start);

    const auto* message = std::get_if<Start>(&decoded);
    ASSERT_NE(message, nullptr);
    EXPECT_EQ(*message, start);
}

TEST(ControlProtocolTests, PauseRoundTrips)
{
    EXPECT_TRUE(std::holds_alternative<Pause>(roundTrip(Pause{})));
}

TEST(ControlProtocolTests, ResumeRoundTrips)
{
    EXPECT_TRUE(std::holds_alternative<Resume>(roundTrip(Resume{})));
}

TEST(ControlProtocolTests, StopRoundTrips)
{
    EXPECT_TRUE(std::holds_alternative<Stop>(roundTrip(Stop{})));
}

TEST(ControlProtocolTests, SetInputRoundTripsTheExactValue)
{
    const SetInput input{"vpot", 0.1 + 1e-17 * 3.0};

    const auto decoded = roundTrip(input);

    const auto* message = std::get_if<SetInput>(&decoded);
    ASSERT_NE(message, nullptr);
    EXPECT_EQ(message->source, "vpot");
    EXPECT_DOUBLE_EQ(message->value, input.value);
}

TEST(ControlProtocolTests, ErrorRoundTripsItsMessage)
{
    const Error error{"timestep too small"};

    const auto decoded = roundTrip(error);

    const auto* message = std::get_if<Error>(&decoded);
    ASSERT_NE(message, nullptr);
    EXPECT_EQ(*message, error);
}

TEST(ControlProtocolTests, ChannelTableRoundTripsEveryChannel)
{
    const ChannelTable table{{{0U, "time"}, {1U, "v(out)"}, {7U, "i(v1)"}}};

    const auto decoded = roundTrip(table);

    const auto* message = std::get_if<ChannelTable>(&decoded);
    ASSERT_NE(message, nullptr);
    EXPECT_EQ(*message, table);
}

TEST(ControlProtocolTests, StartWithAnotherProtocolVersionIsAMismatch)
{
    const std::string text = R"({"type":"start","version":1,"netlist":["V1 1 0 1",".end"]})";

    EXPECT_THROW(decode(text), ProtocolMismatch);
}

TEST(ControlProtocolTests, EncodingANonFiniteInputIsRejected)
{
    for (const double bad : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(),
                             -std::numeric_limits<double>::infinity()}) {
        EXPECT_THROW(encode(SetInput{"vin", bad}), InvalidMessage);
    }
}

TEST(ControlProtocolTests, EncodingAnEmptySelectedChannelIsRejected)
{
    const Start start{{"* divider", ".end"}, {"out", ""}};

    EXPECT_THROW(encode(start), InvalidMessage);
}

TEST(ControlProtocolTests, EncodingDuplicateChannelIdsIsRejected)
{
    const ChannelTable table{{{1U, "time"}, {1U, "v(out)"}}};

    EXPECT_THROW(encode(table), InvalidMessage);
}

struct WireCase {
    std::string name;
    std::string text;
    std::size_t alternative;
};

class ControlProtocolWireTests : public ::testing::TestWithParam<WireCase> {};

TEST_P(ControlProtocolWireTests, DocumentedWireFormatDecodesToItsMessage)
{
    const auto& wire = GetParam();

    const auto decoded = decode(wire.text);

    EXPECT_EQ(decoded.index(), wire.alternative);
}

INSTANTIATE_TEST_SUITE_P(
    ControlProtocolTests, ControlProtocolWireTests,
    ::testing::Values(
        WireCase{"Start", R"({"type":"start","version":2,"netlist":["* t","V1 1 0 1",".end"],"channels":[],"mode":"accurate"})", alternativeOf<Start>()},
        WireCase{"Pause", R"({"type":"pause"})", alternativeOf<Pause>()},
        WireCase{"Resume", R"({"type":"resume"})", alternativeOf<Resume>()},
        WireCase{"SetInput", R"({"type":"set_input","source":"vin","value":-2.5})", alternativeOf<SetInput>()},
        WireCase{"Stop", R"({"type":"stop"})", alternativeOf<Stop>()},
        WireCase{"Error", R"({"type":"error","message":"timestep too small"})", alternativeOf<Error>()},
        WireCase{"ChannelTable", R"json({"type":"channels","channels":[{"id":0,"name":"time"},{"id":1,"name":"v(out)"}]})json",
                 alternativeOf<ChannelTable>()}),
    [](const ::testing::TestParamInfo<WireCase>& wire) { return wire.param.name; });

class ControlProtocolRejectionTests : public ::testing::TestWithParam<std::string> {};

TEST_P(ControlProtocolRejectionTests, MalformedOrUnknownMessageIsRejected)
{
    const auto& text = GetParam();

    EXPECT_THROW(decode(text), InvalidMessage);
}

INSTANTIATE_TEST_SUITE_P(
    ControlProtocolTests, ControlProtocolRejectionTests,
    ::testing::Values(
        "", "not json", "[]", "42", "{}", R"({"type":7})", R"({"type":"launch"})", R"({"type":"pause","extra":1})",
        R"({"type":"start","netlist":["V1 1 0 1"],"channels":[],"mode":"accurate"})",
        R"({"type":"start","version":"2","netlist":["V1 1 0 1"],"channels":[],"mode":"accurate"})",
        R"({"type":"start","version":2,"channels":[],"mode":"accurate"})",
        R"({"type":"start","version":2,"netlist":[],"channels":[],"mode":"accurate"})",
        R"({"type":"start","version":2,"netlist":[1],"channels":[],"mode":"accurate"})",
        R"({"type":"start","version":2,"netlist":["V1 1 0 1"],"mode":"accurate"})",
        R"({"type":"start","version":2,"netlist":["V1 1 0 1"],"channels":"out","mode":"accurate"})",
        R"({"type":"start","version":2,"netlist":["V1 1 0 1"],"channels":[1],"mode":"accurate"})",
        R"({"type":"start","version":2,"netlist":["V1 1 0 1"],"channels":[""],"mode":"accurate"})",
        R"({"type":"start","version":2,"netlist":["V1 1 0 1"],"channels":[]})",
        R"({"type":"start","version":2,"netlist":["V1 1 0 1"],"channels":[],"mode":1})",
        R"({"type":"start","version":2,"netlist":["V1 1 0 1"],"channels":[],"mode":"fast"})",
        R"({"type":"set_input","source":"vin"})",
        R"({"type":"set_input","source":"","value":1.0})", R"({"type":"set_input","source":"vin","value":null})",
        R"({"type":"set_input","source":"vin","value":"1"})", R"({"type":"set_input","source":"vin","value":1e999})",
        R"({"type":"error"})", R"({"type":"error","message":5})", R"({"type":"channels","channels":[]})",
        R"({"type":"channels","channels":[{"id":0,"name":""}]})",
        R"({"type":"channels","channels":[{"id":0,"name":"a"},{"id":0,"name":"b"}]})",
        R"({"type":"channels","channels":[{"id":-1,"name":"a"}]})",
        R"({"type":"channels","channels":[{"id":4294967296,"name":"a"}]})",
        R"({"type":"channels","channels":[{"id":0}]})"));

}
