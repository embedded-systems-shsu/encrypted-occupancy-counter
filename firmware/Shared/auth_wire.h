#ifndef AUTH_WIRE_H
#define AUTH_WIRE_H
#include <stdint.h>

bool radioSend24(const uint8_t packet[24]);
bool radioReceive24(uint8_t packet[24], int timeoutMs);
bool sendFrame(uint16_t code, uint8_t step, const uint8_t *frame, int length);
bool receiveFrame(uint16_t code, uint8_t step, uint8_t *frame, int length);
#endif
