#ifndef AE_H
#define AE_H

#include <stdint.h>

// key: 16 bytes, nonce: 12 bytes, tag: 8 bytes
// adLength and length are in bytes (0-249).
// Use a different nonce for every message encrypted with the same key.
bool ae_encrypt(const uint8_t key[16], const uint8_t nonce[12],
                const uint8_t *ad, int adLength,
                const uint8_t *plain, int length,
                uint8_t *cipher, uint8_t tag[8]);

// Returns false if the tag is wrong or the AE engine isn't ready.
// Only writes to plain after successful verification.
bool ae_decrypt(const uint8_t key[16], const uint8_t nonce[12],
                const uint8_t *ad, int adLength,
                const uint8_t *cipher, int length,
                const uint8_t tag[8], uint8_t *plain);

#endif
