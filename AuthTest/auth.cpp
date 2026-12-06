// Hudson's authentication, data exchange and key exchange protocols.
// Erik: connect the AE engine, add fixed-size radio frames and session checks.
#include "auth.h"
#include "auth_keys.h"
#include "auth_wire.h"
#include "ae.h"
#include <string.h>

static bool valid = false;
static bool ready = false;
static bool seeded = false;
static uint8_t originalChallenge[c_size];
static uint8_t sessionKey[k_size];
static uint8_t bootPrefix[8];
static uint8_t privateSeed[16];
static uint8_t context[24]; // Authentication request and response nonces
static uint8_t peerPrefix[8];
static uint32_t nextCounter = 0;
static uint32_t lastPeerCounter = 0;

void clear() {
    valid = false;
    ready = false;
    memset(sessionKey, 0, sizeof(sessionKey));
    memset(context, 0, sizeof(context));
    lastPeerCounter = 0;
}

void auth_init(bool boardA, const uint8_t seed[24]) {
    clear();
    memcpy(bootPrefix, seed, 8);
    // Keep the two boards' nonce spaces separate.
    bootPrefix[0] &= 0x7f;
    if (boardA) bootPrefix[0] |= 0x80;
    memcpy(privateSeed, seed + 8, 16);
    nextCounter = 0;
    seeded = true;
}

bool isValid() { return valid; }
bool is_valid() { return isValid(); }
bool sessionReady() { return ready; }

static bool makeNonce(uint8_t nonce[12]) {
    if (!seeded || nextCounter == 0xffffffffUL) return false;
    nextCounter++;
    memcpy(nonce, bootPrefix, 8);
    for (int i = 0; i < 4; i++) nonce[8 + i] = nextCounter >> (8 * i);
    return true;
}

static uint32_t nonceCounter(const uint8_t nonce[12]) {
    uint32_t value = 0;
    for (int i = 0; i < 4; i++) value |= (uint32_t)nonce[8 + i] << (8 * i);
    return value;
}

// Derive fresh challenge/key bytes from the private random boot seed.
static bool randomBytes(uint8_t output[16]) {
    uint8_t nonce[12], zero[16] = {}, tag[8];
    const uint8_t ad[] = {'R', 'N', 'G', 16};
    if (!makeNonce(nonce)) return false;
    return ae_encrypt(privateSeed, nonce, ad, sizeof(ad), zero, 16, output, tag);
}

bool challange() { return randomBytes(originalChallenge); }

// Hudson's challenge and tag comparisons.
bool verify_c(const uint8_t challenge[], int length) {
    if (challenge == nullptr || length != c_size) return false;
    bool isCorrect = true;
    for (int i = 0; i < c_size; i++) {
        if (originalChallenge[i] != challenge[i]) isCorrect = false;
    }
    return isCorrect;
}

bool verify_t(const uint8_t tag[], const uint8_t expectedTag[], int length) {
    if (tag == nullptr || expectedTag == nullptr || length != t_size) return false;
    bool isCorrect = true;
    for (int i = 0; i < t_size; i++) {
        if (tag[i] != expectedTag[i]) isCorrect = false;
    }
    return isCorrect;
}

// Authenticate the protocol, step, length and current handshake together.
static int makeAD(uint8_t ad[28], uint16_t code, uint8_t step, int length, int contextLength) {
    ad[0] = code & 255;
    ad[1] = code >> 8;
    ad[2] = step;
    ad[3] = length;
    memcpy(ad + 4, context, contextLength);
    return 4 + contextLength;
}

static bool sendProtected(uint16_t code, uint8_t step, const uint8_t encryptionKey[16],
                          const uint8_t *plain, int length, int contextLength, uint8_t nonce[12]) {
    uint8_t frame[52], ad[28];
    if (length < 0 || length > 32 || !makeNonce(nonce)) return false;
    memcpy(frame, nonce, 12);
    int adLength = makeAD(ad, code, step, length, contextLength);
    if (!ae_encrypt(encryptionKey, nonce, ad, adLength, plain, length, frame + 12, frame + 12 + length)) return false;
    return sendFrame(code, step, frame, length + 20);
}

static bool receiveProtected(uint16_t code, uint8_t step, const uint8_t encryptionKey[16],
                             uint8_t *plain, int length, int contextLength, uint8_t nonce[12], bool checkPeer) {
    uint8_t frame[52], ad[28];
    if (length < 0 || length > 32 || !receiveFrame(code, step, frame, length + 20)) return false;
    memcpy(nonce, frame, 12);
    uint32_t count = nonceCounter(nonce);
    if ((nonce[0] & 0x80) == (bootPrefix[0] & 0x80) || count == 0) return false;
    if (checkPeer && (memcmp(nonce, peerPrefix, 8) != 0 || count <= lastPeerCounter)) return false;
    int adLength = makeAD(ad, code, step, length, contextLength);
    if (!ae_decrypt(encryptionKey, nonce, ad, adLength, frame + 12, length, frame + 12 + length, plain)) return false;
    if (checkPeer) lastPeerCounter = count;
    return true;
}

// Authentication: encrypted challenge, echoed challenge, authenticated ACK.
bool startVerify() {
    clear();
    uint8_t response[16], nonce[12];
    if (!challange()) return false;
    if (!sendProtected(Auth, 1, K1, originalChallenge, 16, 0, nonce)) return false;
    memcpy(context, nonce, 12);
    if (!receiveProtected(Auth, 2, K1, response, 16, 12, nonce, false)) return false;
    if (!verify_c(response, 16)) return false;
    memcpy(context + 12, nonce, 12);
    memcpy(peerPrefix, nonce, 8);
    lastPeerCounter = nonceCounter(nonce);
    if (!sendProtected(Auth, 3, K1, &ack, 1, 24, nonce)) return false;
    valid = true;
    return true;
}

bool respondVerify() {
    clear();
    uint8_t challenge[16], nonce[12], answer;
    if (!receiveProtected(Auth, 1, K1, challenge, 16, 0, nonce, false)) return false;
    memcpy(context, nonce, 12);
    memcpy(peerPrefix, nonce, 8);
    lastPeerCounter = nonceCounter(nonce);
    if (!sendProtected(Auth, 2, K1, challenge, 16, 12, nonce)) return false;
    memcpy(context + 12, nonce, 12);
    if (!receiveProtected(Auth, 3, K1, &answer, 1, 24, nonce, true) || answer != ack) return false;
    valid = true;
    return true;
}

// Private key exchange: request, Kr under KTx, echo under K1, ACK under Kr.
bool start_keys() {
    if (!isValid()) return false;
    uint8_t nonce[12], answer;
    if (!sendProtected(key, 1, K1, nullptr, 0, 24, nonce)) return false;
    if (!receiveProtected(key, 2, KTx, sessionKey, 16, 24, nonce, true)) return false;
    if (!sendProtected(key, 3, K1, sessionKey, 16, 24, nonce)) return false;
    if (!receiveProtected(key, 4, sessionKey, &answer, 1, 24, nonce, true) || answer != ack) return false;
    ready = true;
    return true;
}

bool respond_keys() {
    if (!isValid()) return false;
    uint8_t nonce[12], echoedKey[16];
    if (!receiveProtected(key, 1, K1, nullptr, 0, 24, nonce, true)) return false;
    if (!randomBytes(sessionKey)) return false;
    if (!sendProtected(key, 2, KTx, sessionKey, 16, 24, nonce)) return false;
    if (!receiveProtected(key, 3, K1, echoedKey, 16, 24, nonce, true)) return false;
    if (memcmp(sessionKey, echoedKey, 16) != 0) return false;
    if (!sendProtected(key, 4, sessionKey, &ack, 1, 24, nonce)) return false;
    ready = true;
    return true;
}

// Encrypted data exchange. The ACK contains the nonce of the accepted message.
bool sendData(uint8_t data[], int length) {
    if (!sessionReady() || !data || length <= 0 || length > 32) return false;
    uint8_t sentNonce[12], nonce[12], answer[12];
    if (!sendProtected(DATA, 1, sessionKey, data, length, 24, sentNonce)) return false;
    if (!receiveProtected(DATA, 2, sessionKey, answer, 12, 24, nonce, true)) return false;
    return memcmp(sentNonce, answer, 12) == 0;
}

bool receiveData(uint8_t data[], int length) {
    if (!sessionReady() || !data || length <= 0 || length > 32) return false;
    uint8_t messageNonce[12], nonce[12], decoded[32];
    if (!receiveProtected(DATA, 1, sessionKey, decoded, length, 24, messageNonce, true)) return false;
    if (!sendProtected(DATA, 2, sessionKey, messageNonce, 12, 24, nonce)) return false;
    memcpy(data, decoded, length);
    return true;
}

static void audioAD(uint8_t combined[32], const uint8_t *ad, int adLength, int length) {
    combined[0] = 'A';
    combined[1] = length;
    combined[2] = adLength;
    memcpy(combined + 3, context, 24);
    if (adLength) memcpy(combined + 27, ad, adLength);
}

bool auth_encrypt_audio(const uint8_t *ad, int adLength, const uint8_t *plain,
                        int length, uint8_t nonce[12], uint8_t *cipher, uint8_t tag[8]) {
    uint8_t combined[32];
    if (!ready || adLength < 0 || adLength > 5 || length < 0 || length > 64) return false;
    if (adLength && !ad) return false;
    if (!makeNonce(nonce)) return false;
    audioAD(combined, ad, adLength, length);
    return ae_encrypt(sessionKey, nonce, combined, 27 + adLength, plain, length, cipher, tag);
}

bool auth_decrypt_audio(const uint8_t *ad, int adLength, const uint8_t nonce[12],
                        const uint8_t *cipher, int length, const uint8_t tag[8], uint8_t *plain) {
    uint8_t combined[32];
    if (!ready || adLength < 0 || adLength > 5 || length < 0 || length > 64) return false;
    if (adLength && !ad) return false;
    uint32_t count = nonceCounter(nonce);
    if (memcmp(nonce, peerPrefix, 8) != 0 || count <= lastPeerCounter) return false;
    audioAD(combined, ad, adLength, length);
    if (!ae_decrypt(sessionKey, nonce, combined, 27 + adLength, cipher, length, tag, plain)) return false;
    lastPeerCounter = count;
    return true;
}
