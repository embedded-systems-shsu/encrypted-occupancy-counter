#include "ae.h"
#include <stdint.h>

// Tyler: parts A-C. Erik: parts D-G and the shared functions.
// S0 is bit 0 of state[0], S127 is bit 7 of state[15].
// Key, nonce, AD, plaintext and tag use the same bit order.
static const bool coreReady = true; // Tyler: set true when A-C are done

static inline uint8_t getBit(const uint8_t *bytes, int bit) {
    return (bytes[bit / 8] >> (bit % 8)) & 1;
}

static void setBit(uint8_t *bytes, int bit, bool value) {
    int byteIndex = bit / 8;
    int bitIndex = bit % 8;

    if (value)
        bytes[byteIndex] |= (1 << bitIndex);
    else
        bytes[byteIndex] &= ~(1 << bitIndex);
}

static void xorFrame(uint8_t state[16], uint8_t frame) {
    state[4] ^= frame << 4; // S36-S38
}

// A. Keyed permutation (Pn)
static void keyedPermutation(uint8_t state[16], const uint8_t key[16], int rounds) {
    for (int i = 0; i < rounds; i++) {
        uint8_t firstBit = getBit(state, 0);
        uint8_t secondBit = getBit(state, 47);
        uint8_t thirdBit = getBit(state, 70);
        uint8_t fourthBit = getBit(state, 85);
        uint8_t fifthBit = getBit(state, 91);
        uint8_t keyBit = getBit(key, i % 128);

        uint8_t feedbackBit = firstBit ^ secondBit ^!(thirdBit & fourthBit) ^ fifthBit ^ keyBit;
        for (int j = 0; j < 127; j++) {
            setBit(state, j, getBit(state, j + 1));
        }
        setBit(state, 127, feedbackBit);
    }
}

// B. Initialization (key setup and nonce setup)
static void initialize(uint8_t state[16], const uint8_t key[16], const uint8_t nonce[12]) {
     for (int i = 0; i < 16; i++) {
        state[i] = 0; 
    }
    keyedPermutation(state, key, 1024);
    for (int j = 0; j < 12; j += 4) {
        xorFrame(state, 1);
        keyedPermutation(state, key, 640);
        for (int k = 0; k < 4; k++) {
            state[12 + k] ^= nonce[j + k];
        }
    }
}

// C. Associated data (AD)
static void processAD(uint8_t state[16], const uint8_t key[16], const uint8_t *ad, int length) {
    for (int i = 0; i < length; i += 4) {
        xorFrame(state, 3);
        keyedPermutation(state, key, 640);
        for (int j = 0; j < 4 && i + j < length; j++) {
            state[12 + j] ^= ad[i + j];
        }
    }
}

// D. Encryption
static void encryptData(uint8_t state[16], const uint8_t key[16],
                        const uint8_t *plain, int length, uint8_t *cipher) {
    for (int i = 0; i < length; i += 4) {
        xorFrame(state, 5);
        keyedPermutation(state, key, 1024);

        for (int j = 0; j < 4 && i + j < length; j++) {
            uint8_t value = plain[i + j];
            state[12 + j] ^= value;
            cipher[i + j] = state[8 + j] ^ value;
        }
    }
}

// E. Authentication tag
static void makeTag(uint8_t state[16], const uint8_t key[16], uint8_t tag[8]) {
    xorFrame(state, 7);
    keyedPermutation(state, key, 1024);
    for (int i = 0; i < 4; i++) tag[i] = state[8 + i];

    xorFrame(state, 7);
    keyedPermutation(state, key, 640);
    for (int i = 0; i < 4; i++) tag[4 + i] = state[8 + i];
}

// F. Decryption
static void decryptData(uint8_t state[16], const uint8_t key[16],
                        const uint8_t *cipher, int length, uint8_t *plain) {
    for (int i = 0; i < length; i += 4) {
        xorFrame(state, 5);
        keyedPermutation(state, key, 1024);

        for (int j = 0; j < 4 && i + j < length; j++) {
            uint8_t value = state[8 + j] ^ cipher[i + j];
            plain[i + j] = value;
            state[12 + j] ^= value;
        }
    }
}

// G. Verification
static bool verifyTag(uint8_t state[16], const uint8_t key[16], const uint8_t tag[8]) {
    uint8_t expected[8];
    makeTag(state, key, expected);

    uint8_t difference = 0;
    for (int i = 0; i < 8; i++) difference |= expected[i] ^ tag[i];
    return difference == 0;
}

bool ae_encrypt(const uint8_t key[16], const uint8_t nonce[12],
                const uint8_t *ad, int adLength,
                const uint8_t *plain, int length,
                uint8_t *cipher, uint8_t tag[8]) {
    if (!coreReady || !key || !nonce || !tag) return false;
    if (adLength < 0 || adLength >= 250 || length < 0 || length >= 250) return false;
    if (adLength > 0 && !ad) return false;
    if (length > 0 && (!plain || !cipher)) return false;

    uint8_t state[16];
    initialize(state, key, nonce);
    processAD(state, key, ad, adLength);
    encryptData(state, key, plain, length, cipher);
    makeTag(state, key, tag);
    return true;
}

bool ae_decrypt(const uint8_t key[16], const uint8_t nonce[12],
                const uint8_t *ad, int adLength,
                const uint8_t *cipher, int length,
                const uint8_t tag[8], uint8_t *plain) {
    if (!coreReady || !key || !nonce || !tag) return false;
    if (adLength < 0 || adLength >= 250 || length < 0 || length >= 250) return false;
    if (adLength > 0 && !ad) return false;
    if (length > 0 && (!cipher || !plain)) return false;

    uint8_t state[16];
    uint8_t decoded[249];
    initialize(state, key, nonce);
    processAD(state, key, ad, adLength);
    decryptData(state, key, cipher, length, decoded);
    if (!verifyTag(state, key, tag)) return false;

    for (int i = 0; i < length; i++) plain[i] = decoded[i];
    return true;
}
