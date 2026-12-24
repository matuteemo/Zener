#pragma once

#include <zener/sim/ipc/ControlProtocol.hpp>

namespace zener::sim::ipc {

void validate(const Start& message);
void validate(const SetInput& message);
void validate(const SetFullChannels& message);
void validate(const ChannelTable& message);
void validate(const Overload& message);

}
