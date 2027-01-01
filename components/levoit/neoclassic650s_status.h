#pragma once
#include <cstddef>
#include <cstdint>
#include "levoit_device.h"
#include "types.h"

namespace levoit {

// NeoClassic 650S status, CMD 02 30 55, and the same fields in the ACK to
// 02 31 55. TLV, but with a field of up to 9 bytes (22, the night light), so
// it does not go through extract_tlvs_from_payload, which stops at 8.
void decode_neoclassic650s_status(LevoitDevice *self, const uint8_t *payload, size_t payload_len);

// Timer report, CMD 02 1B 50: tag 01 total, 02 remaining, seconds
void decode_neoclassic650s_timer(LevoitDevice *self, const uint8_t *payload, size_t payload_len);

}  // namespace levoit
