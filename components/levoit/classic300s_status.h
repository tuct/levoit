#pragma once
#include <cstddef>
#include <cstdint>
#include "levoit_device.h"
#include "types.h"

namespace levoit {

// Classic 300S status, CMD 01 85 40 (pushed as REPORT 0x02) and the same
// payload in the ACK to 01 84 40. 16 bytes on MCU 1.0.25.
void decode_classic300s_status(LevoitDevice *self,
                               const uint8_t *payload,
                               size_t payload_len);

}  // namespace levoit
