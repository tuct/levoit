#pragma once
#include <cstdint>
#include <vector>
#include "types.h"

namespace levoit {

class LevoitDevice;

// NeoClassic 650S (LUH-N651S): TLV commands, 115200 baud
std::vector<uint8_t> build_neoclassic650s_command(LevoitDevice *self, CommandType cmd);

}  // namespace levoit
