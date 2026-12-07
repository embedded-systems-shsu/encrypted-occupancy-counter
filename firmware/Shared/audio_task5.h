
#ifndef AUDIO_TASK5_H
#define AUDIO_TASK5_H

#include <stdint.h>

// Sound IDs match Esra's buzzer driver: enter=0, exit=1, warning=2.
#define AUDIO_T5_SOUND_COUNT 3
#define AUDIO_T5_MAX_NOTES 16

#define AUDIO_T5_RADIO_PACKET_SIZE 24
#define AUDIO_T5_NONCE_SIZE        12
#define AUDIO_T5_TAG_SIZE          8
#define AUDIO_T5_MAX_SOUND_SIZE    (AUDIO_T5_MAX_NOTES * 4)
#define AUDIO_T5_MAX_FRAME_SIZE    (AUDIO_T5_NONCE_SIZE + AUDIO_T5_MAX_SOUND_SIZE + AUDIO_T5_TAG_SIZE)

// Return true only when encryption succeeds and all output lengths are valid.
// nonce must contain exactly 12 bytes; ciphertext length must equal plaintext length;
// tag must contain exactly 8 bytes.
typedef bool (*AudioT5EncryptFn)(
    const uint8_t *ad, int adLength, const uint8_t *plain, int plainLength,
    uint8_t *nonce, uint8_t *cipher, uint8_t *tag);

// Return true ONLY if authentication-tag verification succeeds.
// On false, the caller must not use the plaintext.
typedef bool (*AudioT5DecryptFn)(
    const uint8_t *ad, int adLength, const uint8_t *nonce, const uint8_t *cipher, int cipherLength,
    const uint8_t *tag, uint8_t *plain);

// Callback that sends exactly 24 bytes through the existing radio driver.
// Return true when the packet was accepted by the radio driver.
typedef bool (*AudioT5SendPacketFn)(const uint8_t *packet);

// Load a verified sound on Board A.
typedef bool (*AudioT5LoadFn)(uint8_t sound, const uint8_t *data, int length);

// Install the Task 4 AE functions and radio packet sender before using Task 5.
void audio_t5_init(AudioT5EncryptFn encryptFn,
                   AudioT5DecryptFn decryptFn,
                   AudioT5SendPacketFn sendFn, AudioT5LoadFn loadFn);

// Encrypt one buzzer sound and send it as one or more 24-byte radio packets.
// The plaintext is the buzzer format: 4 bytes per note, little-endian.
// Returns false if callbacks are missing, data is invalid, encryption fails,
// or any packet send fails.
bool audio_t5_send_sound(uint8_t sound,
                         const uint8_t *soundData, uint8_t soundLength);

// Pass each received 24-byte radio packet to this function.
// It returns true only after a complete frame is received, authentication
// succeeds, and the load callback accepts the decrypted note data.
bool audio_t5_receive_packet(const uint8_t *packet, uint8_t packetLength);

// Clear an incomplete received frame (for example after a radio reset).
void audio_t5_reset_receiver(void);

// Call only when a new authenticated session starts.
void audio_t5_new_session(void);

#endif
