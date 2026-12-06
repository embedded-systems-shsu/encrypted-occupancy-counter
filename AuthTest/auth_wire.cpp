#include "auth_wire.h"
#include "auth.h"
#include "mbed.h"
#include "nRF24L01P.h"
#include <string.h>

extern nRF24L01P my_nrf24l01p;

bool radioSend24(const uint8_t packet[24]) {
    char bytes[24];
    memcpy(bytes, packet, 24);
    // Give the other board time to return to receive mode and drain its FIFO.
    ThisThread::sleep_for(8ms);
    return my_nrf24l01p.write(NRF24L01P_PIPE_P0, bytes, 24) == 24;
}

bool radioReceive24(uint8_t packet[24], int timeoutMs) {
    Timer timer;
    timer.start();
    do {
        if (my_nrf24l01p.readable()) {
            if (my_nrf24l01p.read(NRF24L01P_PIPE_P0, (char *)packet, 24) == 24) return true;
        }
        ThisThread::sleep_for(2ms);
    } while (timer.elapsed_time() < std::chrono::milliseconds(timeoutMs));
    return false;
}

// Each packet has a 4-byte header and up to 20 bytes of the encrypted frame.
bool sendFrame(uint16_t code, uint8_t step, const uint8_t *frame, int length) {
    for (int offset = 0; offset < length; offset += 20) {
        uint8_t packet[24] = {};
        packet[0] = code & 255;
        packet[1] = code >> 8;
        packet[2] = step;
        packet[3] = offset / 20;
        int count = length - offset;
        if (count > 20) count = 20;
        memcpy(packet + 4, frame + offset, count);
        if (!radioSend24(packet)) return false;
    }
    return true;
}

bool receiveFrame(uint16_t code, uint8_t step, uint8_t *frame, int length) {
    Timer timer;
    timer.start();
    int offset = 0;
    // B may still be waiting for an ACK when A starts listening again.
    int timeoutMs = 3000;
    if (code == Auth && step == 1) timeoutMs = 6000;
    while (timer.elapsed_time() < std::chrono::milliseconds(timeoutMs)) {
        uint8_t packet[24];
        if (!radioReceive24(packet, 20)) continue;
        if (packet[0] != (code & 255) || packet[1] != (code >> 8) || packet[2] != step) continue;
        if (packet[3] == 0) offset = 0;
        if (packet[3] != offset / 20) continue;
        int count = length - offset;
        if (count > 20) count = 20;
        memcpy(frame + offset, packet + 4, count);
        offset += count;
        if (offset == length) return true;
    }
    return false;
}
