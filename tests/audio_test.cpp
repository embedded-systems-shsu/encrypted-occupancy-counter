#include "audio_task5.h"
#include "ae.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Test callbacks use the actual AE engine, a test key and a different test nonce for each update.
static uint8_t key[16] = {1};
static uint8_t packets[6][24];
static uint8_t notes[64];
static int packetCount = 0;
static int loaded = 0;
static int expectedLength = 64;
static int expectedSound = 1;
static uint8_t nextNonce = 0;

bool encrypt(const uint8_t *ad, int adLength, const uint8_t *plain,
             int length, uint8_t *nonce, uint8_t *cipher, uint8_t *tag) {
    memset(nonce, 0, 12);
    nonce[0] = ++nextNonce;
    return ae_encrypt(key, nonce, ad, adLength, plain, length, cipher, tag);
}

bool decrypt(const uint8_t *ad, int adLength, const uint8_t *nonce,
             const uint8_t *cipher, int length, const uint8_t *tag, uint8_t *plain) {
    return ae_decrypt(key, nonce, ad, adLength, cipher, length, tag, plain);
}

bool savePacket(const uint8_t *packet) {
    assert(packetCount < 6);
    memcpy(packets[packetCount++], packet, 24);
    return true;
}

bool loadSound(uint8_t sound, const uint8_t *data, int length) {
    assert(sound == expectedSound && length == expectedLength);
    assert(memcmp(data, notes, length) == 0);
    loaded++;
    return true;
}

int main() {
    // Sixteen notes, each 1000 Hz for 100 ms.
    for (int i = 0; i < 64; i += 4) {
        notes[i] = 0xe8;
        notes[i + 1] = 3;
        notes[i + 2] = 100;
        notes[i + 3] = 0;
    }
    audio_t5_init(encrypt, decrypt, savePacket, loadSound);
    if (!audio_t5_send_sound(1, notes, 64)) {
        puts("Audio encryption failed (is the AE engine ready?)");
        return 1;
    }
    assert(packetCount == 6);
    puts("Six audio packets created");

    // Change the sound ID or sequence in all fragments, then try to load them.
    for (int field = 3; field <= 4; field++) {
        for (int i = 0; i < 6; i++) {
            uint8_t changed[24];
            memcpy(changed, packets[i], 24);
            if (field == 3) changed[field] = 2;
            else changed[field] ^= 2;
            assert(!audio_t5_receive_packet(changed, 24));
        }
        assert(loaded == 0);
    }
    for (int i = 0; i < 6; i++) {
        uint8_t changed[24];
        memcpy(changed, packets[i], 24);
        if (i == 1) changed[10] ^= 1;
        assert(!audio_t5_receive_packet(changed, 24));
    }
    assert(loaded == 0);
    puts("Changed audio data rejected");

    // Receive out of order with a duplicate fragment.
    assert(!audio_t5_receive_packet(packets[5], 24));
    for (int i = 5; i > 0; i--) assert(!audio_t5_receive_packet(packets[i], 24));
    assert(audio_t5_receive_packet(packets[0], 24));
    assert(loaded == 1);
    puts("Audio reassembled and loaded");

    for (int i = 0; i < 6; i++) assert(!audio_t5_receive_packet(packets[i], 24));
    assert(loaded == 1);
    puts("Repeated sound update rejected");

    // The button presets use two notes (8 bytes, two radio packets).
    packetCount = 0;
    expectedSound = 0;
    expectedLength = 8;
    assert(audio_t5_send_sound(0, notes, 8));
    assert(packetCount == 2);
    assert(!audio_t5_receive_packet(packets[0], 24));
    assert(audio_t5_receive_packet(packets[1], 24));
    assert(loaded == 2);
    puts("Two-note sound loaded");
}
