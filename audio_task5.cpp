
// Original audio fragmentation and reassembly by Samuel Rubio.
// Erik: AE associated data, replay checks and board-independent load callback.
#include "audio_task5.h"
#include <cstring>

namespace {
    // Packet layout (24 bytes total):
    // 0-1 magic, 2 version, 3 sound, 4-5 sequence,
    // 6 fragment index, 7 fragment count, 8 total frame length,
    // 9 reserved, 10-23 fragment data (14 bytes).
    static const uint8_t MAGIC_0 = 0xA5;
    static const uint8_t MAGIC_1 = 0x5A;
    static const uint8_t VERSION = 0x01;
    static const uint8_t HEADER_SIZE = 10;
    static const uint8_t FRAGMENT_DATA_SIZE =
        AUDIO_T5_RADIO_PACKET_SIZE - HEADER_SIZE;
    static const uint8_t MAX_FRAGMENTS =
        (AUDIO_T5_MAX_FRAME_SIZE + FRAGMENT_DATA_SIZE - 1) /
        FRAGMENT_DATA_SIZE;

    static AudioT5EncryptFn g_encrypt = nullptr;
    static AudioT5DecryptFn g_decrypt = nullptr;
    static AudioT5SendPacketFn g_send = nullptr;
    static AudioT5LoadFn g_load = nullptr;
    static uint16_t g_nextSequence = 1;
    static uint16_t g_lastSequence = 0;

    static struct {
        bool active;
        uint8_t sound;
        uint16_t sequence;
        uint8_t fragmentCount;
        uint8_t frameLength;
        uint8_t receivedMask;
        uint8_t frame[AUDIO_T5_MAX_FRAME_SIZE];
    } g_rx = {};

    static bool validSound(uint8_t sound) {
        return sound < AUDIO_T5_SOUND_COUNT;
    }

    static void write16le(uint8_t *p, uint16_t value) {
        p[0] = (uint8_t)(value & 0xFF);
        p[1] = (uint8_t)(value >> 8);
    }

    static uint16_t read16le(const uint8_t *p) {
        return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
    }

    static void clearRx(void) {
        g_rx.active = false;
        g_rx.sound = 0;
        g_rx.sequence = 0;
        g_rx.fragmentCount = 0;
        g_rx.frameLength = 0;
        g_rx.receivedMask = 0;
        memset(g_rx.frame, 0, sizeof(g_rx.frame));
    }
}

void audio_t5_init(AudioT5EncryptFn encryptFn,
                   AudioT5DecryptFn decryptFn,
                   AudioT5SendPacketFn sendFn, AudioT5LoadFn loadFn) {
    g_encrypt = encryptFn;
    g_decrypt = decryptFn;
    g_send = sendFn;
    g_load = loadFn;
    audio_t5_new_session();
}

bool audio_t5_send_sound(uint8_t sound,
                         const uint8_t *soundData, uint8_t soundLength) {
    if (!validSound(sound) || soundData == nullptr) return false;
    if (g_encrypt == nullptr || g_send == nullptr) return false;

    // The buzzer accepts 1..16 notes, each exactly 4 bytes.
    if (soundLength < 4 || soundLength > AUDIO_T5_MAX_SOUND_SIZE ||
        (soundLength % 4) != 0) {
        return false;
    }

    uint8_t nonce[AUDIO_T5_NONCE_SIZE] = {};
    uint8_t cipher[AUDIO_T5_MAX_SOUND_SIZE] = {};
    uint8_t tag[AUDIO_T5_TAG_SIZE] = {};

    // Authenticate sound ID, sequence, version and sound length.
    if (g_nextSequence == 0) return false;
    const uint16_t sequence = g_nextSequence++;
    uint8_t ad[5] = {VERSION, sound, 0, 0, soundLength};
    write16le(ad + 2, sequence);
    if (!g_encrypt(ad, sizeof(ad), soundData, soundLength, nonce, cipher, tag)) {
        return false;
    }

    // Encrypted frame = nonce || ciphertext || authentication tag.
    uint8_t frame[AUDIO_T5_MAX_FRAME_SIZE] = {};
    memcpy(frame, nonce, AUDIO_T5_NONCE_SIZE);
    memcpy(frame + AUDIO_T5_NONCE_SIZE, cipher, soundLength);
    memcpy(frame + AUDIO_T5_NONCE_SIZE + soundLength, tag, AUDIO_T5_TAG_SIZE);

    const uint8_t frameLength =
        (uint8_t)(AUDIO_T5_NONCE_SIZE + soundLength + AUDIO_T5_TAG_SIZE);
    const uint8_t fragmentCount =
        (uint8_t)((frameLength + FRAGMENT_DATA_SIZE - 1) /
                  FRAGMENT_DATA_SIZE);

    for (uint8_t index = 0; index < fragmentCount; ++index) {
        uint8_t packet[AUDIO_T5_RADIO_PACKET_SIZE] = {};
        packet[0] = MAGIC_0;
        packet[1] = MAGIC_1;
        packet[2] = VERSION;
        packet[3] = (uint8_t)sound;
        write16le(packet + 4, sequence);
        packet[6] = index;
        packet[7] = fragmentCount;
        packet[8] = frameLength;
        packet[9] = 0; // Reserved for future protocol use.

        const uint8_t offset = (uint8_t)(index * FRAGMENT_DATA_SIZE);
        uint8_t bytesThisFragment =
            (uint8_t)(frameLength - offset);
        if (bytesThisFragment > FRAGMENT_DATA_SIZE) {
            bytesThisFragment = FRAGMENT_DATA_SIZE;
        }
        memcpy(packet + HEADER_SIZE, frame + offset, bytesThisFragment);

        if (!g_send(packet)) {
            return false;
        }
    }
    return true;
}

bool audio_t5_receive_packet(const uint8_t *packet, uint8_t packetLength) {
    if (packet == nullptr || packetLength != AUDIO_T5_RADIO_PACKET_SIZE) {
        return false;
    }
    if (g_decrypt == nullptr || g_load == nullptr) return false;

    if (packet[0] != MAGIC_0 || packet[1] != MAGIC_1 ||
        packet[2] != VERSION || packet[9] != 0) {
        return false;
    }

    const uint8_t sound = packet[3];
    const uint16_t sequence = read16le(packet + 4);
    const uint8_t index = packet[6];
    const uint8_t count = packet[7];
    const uint8_t frameLength = packet[8];

    if (sound >= AUDIO_T5_SOUND_COUNT || sequence <= g_lastSequence || count == 0 || count > MAX_FRAGMENTS ||
        index >= count || frameLength < (AUDIO_T5_NONCE_SIZE + 4 + AUDIO_T5_TAG_SIZE) ||
        frameLength > AUDIO_T5_MAX_FRAME_SIZE) {
        return false;
    }

    const uint8_t expectedCount =
        (uint8_t)((frameLength + FRAGMENT_DATA_SIZE - 1) /
                  FRAGMENT_DATA_SIZE);
    if (count != expectedCount) return false;

    // One in-progress audio message is supported at a time. A new sequence
    // starts a fresh reassembly buffer.
    if (!g_rx.active || g_rx.sequence != sequence) {
        clearRx();
        g_rx.active = true;
        g_rx.sound = sound;
        g_rx.sequence = sequence;
        g_rx.fragmentCount = count;
        g_rx.frameLength = frameLength;
    } else if (g_rx.sound != sound || g_rx.fragmentCount != count ||
               g_rx.frameLength != frameLength) {
        clearRx();
        return false;
    }

    const uint8_t bit = (uint8_t)(1U << index);
    const uint8_t offset = (uint8_t)(index * FRAGMENT_DATA_SIZE);
    uint8_t bytesThisFragment = (uint8_t)(frameLength - offset);
    if (bytesThisFragment > FRAGMENT_DATA_SIZE) {
        bytesThisFragment = FRAGMENT_DATA_SIZE;
    }

    // Ignore duplicate fragments; otherwise copy this fragment.
    if ((g_rx.receivedMask & bit) == 0) {
        memcpy(g_rx.frame + offset, packet + HEADER_SIZE, bytesThisFragment);
        g_rx.receivedMask |= bit;
    }

    const uint8_t completeMask = (uint8_t)((1U << count) - 1U);
    if (g_rx.receivedMask != completeMask) return false;

    const uint8_t cipherLength =
        (uint8_t)(frameLength - AUDIO_T5_NONCE_SIZE - AUDIO_T5_TAG_SIZE);
    if (cipherLength % 4 != 0) { clearRx(); return false; }
    uint8_t plain[AUDIO_T5_MAX_SOUND_SIZE] = {};

    const uint8_t *nonce = g_rx.frame;
    const uint8_t *cipher = g_rx.frame + AUDIO_T5_NONCE_SIZE;
    const uint8_t *tag = cipher + cipherLength;

    // The decrypt callback MUST verify the tag before returning true.
    uint8_t ad[5] = {VERSION, g_rx.sound, 0, 0, cipherLength};
    write16le(ad + 2, g_rx.sequence);
    const bool authenticated =
        g_decrypt(ad, sizeof(ad), nonce, cipher, cipherLength, tag, plain);

    const uint8_t receivedSound = g_rx.sound;
    const uint16_t receivedSequence = g_rx.sequence;
    clearRx();

    if (!authenticated) {
        return false;
    }

    // The load callback validates note frequencies/durations and preserves
    // its previous sound if the new note data is invalid.
    g_lastSequence = receivedSequence;
    return g_load(receivedSound, plain, cipherLength);
}

void audio_t5_reset_receiver(void) {
    clearRx();
}

void audio_t5_new_session(void) {
    g_nextSequence = 1;
    g_lastSequence = 0;
    clearRx();
}
