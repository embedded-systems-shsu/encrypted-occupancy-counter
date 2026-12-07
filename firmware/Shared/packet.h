#ifndef PACKET_H
#define PACKET_H

#include <stdint.h>

// Temporary plaintext packet format for testing the hardware together.
const uint32_t EXIT_PACKET = 0x45584954;
const uint32_t STATUS_PACKET = 0x53544154;
struct Packet {
    uint32_t type;
    uint32_t timestamp;
    uint32_t exitTotal;
    uint32_t occupancy;
    uint32_t entryTotal;
    uint32_t reserved;
};
static_assert(sizeof(Packet) == 24, "Radio packet must be 24 bytes");

#endif
