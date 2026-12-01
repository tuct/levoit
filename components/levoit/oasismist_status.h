#pragma once
#include <cstddef>
#include <cstdint>
#include "levoit_device.h"
#include "types.h"

namespace levoit {

// OasisMist 450S status, CMD 01 11 41 (pushed as REPORT 0x02) and the same
// payload in the ACK to 01 10 41. 28 bytes on MCU 1.0.21.
void decode_oasismist_status(LevoitDevice *self,
                             const uint8_t *payload,
                             size_t payload_len);

}  // namespace levoit
