#ifndef UBST_PROTOCOL_H
#define UBST_PROTOCOL_H

#include <cstdint>

#pragma pack(push, 1)

// USB Bulk Stream Transport (UBST) Wire Protocol Definitions
// Magic value: 0x55425354 ("UBST" in ASCII / Little-Endian: 'U'=0x55, 'B'=0x42, 'S'=0x53, 'T'=0x54)
constexpr uint32_t UBST_MAGIC = 0x55425354;
constexpr uint32_t UBST_MAX_PAYLOAD_SIZE = 65536; // 64 KB

struct PacketHeader {
    uint32_t magic;          // Must equal UBST_MAGIC (0x55425354)
    uint32_t payload_length; // Payload size in bytes (0 to 65536)
    uint64_t timestamp_us;   // Timestamp in microseconds
};

#pragma pack(pop)

static_assert(sizeof(PacketHeader) == 16, "PacketHeader must be exactly 16 bytes");

#endif // UBST_PROTOCOL_H
