#include <zener/sim/ipc/ControlChannel.hpp>

#include <gtest/gtest.h>

#include <sys/socket.h>
#include <unistd.h>

#include <cstdint>
#include <cstring>
#include <future>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

using zener::sim::ipc::ChannelTable;
using zener::sim::ipc::ControlChannel;
using zener::sim::ipc::ControlChannelError;
using zener::sim::ipc::ControlMessage;
using zener::sim::ipc::encode;
using zener::sim::ipc::Error;
using zener::sim::ipc::InvalidMessage;
using zener::sim::ipc::maxFrameBytes;
using zener::sim::ipc::Pause;
using zener::sim::ipc::Resume;
using zener::sim::ipc::SetFullChannels;
using zener::sim::ipc::SetInput;
using zener::sim::ipc::Start;
using zener::sim::ipc::Stop;

std::string header(std::uint32_t payloadBytes)
{
    std::string bytes(sizeof(payloadBytes), '\0');
    std::memcpy(bytes.data(), &payloadBytes, sizeof(payloadBytes));
    return bytes;
}

std::string frame(std::string_view payload)
{
    return header(static_cast<std::uint32_t>(payload.size())).append(payload);
}

std::string textOf(const std::optional<ControlMessage>& message)
{
    return message ? encode(*message) : "no message";
}

class RawPeer {
public:
    RawPeer()
    {
        int descriptors[2]{-1, -1};
        EXPECT_EQ(socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, descriptors), 0);
        raw = descriptors[0];
        channelFd = descriptors[1];
    }

    RawPeer(const RawPeer&) = delete;
    RawPeer& operator=(const RawPeer&) = delete;

    ~RawPeer() { hangUp(); }

    ControlChannel channel() const { return ControlChannel{channelFd}; }

    void write(std::string_view bytes) const
    {
        EXPECT_EQ(::send(raw, bytes.data(), bytes.size(), MSG_NOSIGNAL), static_cast<ssize_t>(bytes.size()));
    }

    void hangUp()
    {
        if (raw >= 0) {
            close(raw);
            raw = -1;
        }
    }

private:
    int raw{-1};
    int channelFd{-1};
};

struct MessageCase {
    std::string name;
    ControlMessage message;
};

void PrintTo(const MessageCase& messageCase, std::ostream* stream)
{
    *stream << messageCase.name;
}

class ControlChannelMessageTests : public ::testing::TestWithParam<MessageCase> {};

TEST_P(ControlChannelMessageTests, SentMessageIsReceivedUnchanged)
{
    auto [client, worker] = ControlChannel::createPair();

    client.send(GetParam().message);
    const ControlMessage received = worker.receive();

    EXPECT_EQ(encode(received), encode(GetParam().message));
}

INSTANTIATE_TEST_SUITE_P(ControlChannelTests, ControlChannelMessageTests,
                         ::testing::Values(MessageCase{"Start", Start{{"title", "", ".end"}}},
                                           MessageCase{"Pause", Pause{}}, MessageCase{"Resume", Resume{}},
                                           MessageCase{"SetInput", SetInput{"VSW", 0.1}},
                                           MessageCase{"FullChannels", SetFullChannels{{"out"}}},
                                           MessageCase{"Stop", Stop{}}, MessageCase{"Error", Error{"it failed"}},
                                           MessageCase{"Channels", ChannelTable{{{0, "time"}, {1, "out"}}}}),
                         [](const auto& testInfo) { return testInfo.param.name; });

TEST(ControlChannelTests, NetlistLargerThanTheSocketBufferRoundTrips)
{
    auto [client, worker] = ControlChannel::createPair();
    const Start start{std::vector<std::string>(40000, std::string(100, 'R'))};
    int sendBufferBytes = 0;
    socklen_t length = sizeof(sendBufferBytes);
    getsockopt(client.fd(), SOL_SOCKET, SO_SNDBUF, &sendBufferBytes, &length);

    auto sending = std::async(std::launch::async, [&sender = client, &start] { sender.send(start); });
    const ControlMessage received = worker.receive();
    sending.get();

    EXPECT_GT(encode(start).size(), static_cast<std::size_t>(sendBufferBytes));
    EXPECT_TRUE(encode(received) == encode(start));
}

TEST(ControlChannelTests, ConsecutiveMessagesKeepTheirOrder)
{
    auto [client, worker] = ControlChannel::createPair();

    client.send(Pause{});
    client.send(Resume{});
    client.send(Stop{});

    EXPECT_EQ(encode(worker.receive()), encode(Pause{}));
    EXPECT_EQ(encode(worker.receive()), encode(Resume{}));
    EXPECT_EQ(encode(worker.receive()), encode(Stop{}));
}

TEST(ControlChannelTests, BothEndpointsSendAndReceive)
{
    auto [client, worker] = ControlChannel::createPair();

    client.send(Pause{});
    worker.send(Error{"it failed"});

    EXPECT_EQ(encode(worker.receive()), encode(Pause{}));
    EXPECT_EQ(encode(client.receive()), encode(Error{"it failed"}));
}

TEST(ControlChannelTests, TryReceiveWithoutDataReturnsNothing)
{
    const RawPeer peer;
    ControlChannel channel = peer.channel();

    const auto received = channel.tryReceive();

    EXPECT_FALSE(received.has_value());
}

TEST(ControlChannelTests, TryReceiveReturnsAFrameOnlyOnceItIsComplete)
{
    const RawPeer peer;
    ControlChannel channel = peer.channel();
    const std::string bytes = frame(encode(Pause{}));

    peer.write(bytes.substr(0, 6));
    const auto partial = channel.tryReceive();
    peer.write(bytes.substr(6));
    const auto complete = channel.tryReceive();

    EXPECT_FALSE(partial.has_value());
    EXPECT_EQ(textOf(complete), encode(Pause{}));
}

TEST(ControlChannelTests, HeaderAtTheFrameLimitIsAccepted)
{
    const RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.write(header(maxFrameBytes));
    const auto received = channel.tryReceive();

    EXPECT_FALSE(received.has_value());
}

TEST(ControlChannelTests, HeaderAboveTheFrameLimitIsRejected)
{
    const RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.write(header(maxFrameBytes + 1));

    EXPECT_THROW(channel.receive(), ControlChannelError);
}

TEST(ControlChannelTests, TryReceiveRejectsAHeaderAboveTheFrameLimit)
{
    const RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.write(header(maxFrameBytes + 1));

    EXPECT_THROW(channel.tryReceive(), ControlChannelError);
}

TEST(ControlChannelTests, SendingAMessageAboveTheFrameLimitIsRejected)
{
    auto [client, worker] = ControlChannel::createPair();
    const Start start{{std::string(maxFrameBytes, 'R')}};

    EXPECT_THROW(client.send(start), ControlChannelError);
}

TEST(ControlChannelTests, TruncatedPayloadIsRejected)
{
    RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.write(header(100) + "{\"type\"");
    peer.hangUp();

    EXPECT_THROW(channel.receive(), ControlChannelError);
}

TEST(ControlChannelTests, TruncatedHeaderIsRejected)
{
    RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.write(header(100).substr(0, 2));
    peer.hangUp();

    EXPECT_THROW(channel.receive(), ControlChannelError);
}

TEST(ControlChannelTests, ReceivingFromAClosedPeerIsAnError)
{
    RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.hangUp();

    EXPECT_THROW(channel.receive(), ControlChannelError);
    EXPECT_THROW(channel.tryReceive(), ControlChannelError);
}

TEST(ControlChannelTests, SendingToAClosedPeerIsAnError)
{
    RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.hangUp();

    EXPECT_THROW(channel.send(Pause{}), ControlChannelError);
}

TEST(ControlChannelTests, MessageSentBeforeThePeerClosedIsStillReceived)
{
    RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.write(frame(encode(Stop{})));
    peer.hangUp();

    EXPECT_EQ(textOf(channel.tryReceive()), encode(Stop{}));
}

TEST(ControlChannelTests, CompleteFrameWithAnInvalidPayloadIsRejected)
{
    const RawPeer peer;
    ControlChannel channel = peer.channel();

    peer.write(frame("not json"));

    EXPECT_THROW(channel.receive(), InvalidMessage);
}

}
