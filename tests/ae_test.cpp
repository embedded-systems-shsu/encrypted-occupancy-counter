#include "ae.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
    uint8_t key[16];
    uint8_t nonce[12];
    for (int i = 0; i < 16; i++) key[i] = i;
    for (int i = 0; i < 12; i++) nonce[i] = i;

    uint8_t ad[] = {'A', 'D', '!'};
    uint8_t message[] = {'h', 'e', 'l', 'l', 'o'};
    uint8_t cipher[5];
    uint8_t tag[8];
    uint8_t decoded[5];

    if (!ae_encrypt(key, nonce, ad, 3, message, 5, cipher, tag)) {
        puts("AE engine isn't ready yet");
        return 1;
    }

    // Expected values from a separate implementation of the PDF's steps.
    uint8_t expectedCipher[] = {0x52, 0x7f, 0x25, 0x18, 0xee};
    uint8_t expectedTag[] = {0x05, 0x99, 0x12, 0x76, 0xfa, 0xb4, 0x07, 0x8a};
    assert(memcmp(cipher, expectedCipher, 5) == 0);
    assert(memcmp(tag, expectedTag, 8) == 0);
    puts("Expected ciphertext and tag match");

    assert(ae_decrypt(key, nonce, ad, 3, cipher, 5, tag, decoded));
    assert(memcmp(message, decoded, 5) == 0);
    puts("Encryption and decryption passed");

    memset(decoded, 0, sizeof(decoded));
    cipher[0] ^= 1;
    assert(!ae_decrypt(key, nonce, ad, 3, cipher, 5, tag, decoded));
    for (int i = 0; i < 5; i++) assert(decoded[i] == 0);
    cipher[0] ^= 1;

    tag[0] ^= 1;
    assert(!ae_decrypt(key, nonce, ad, 3, cipher, 5, tag, decoded));
    tag[0] ^= 1;

    ad[0] ^= 1;
    assert(!ae_decrypt(key, nonce, ad, 3, cipher, 5, tag, decoded));
    ad[0] ^= 1;

    nonce[0] ^= 1;
    assert(!ae_decrypt(key, nonce, ad, 3, cipher, 5, tag, decoded));
    nonce[0] ^= 1;

    key[0] ^= 1;
    assert(!ae_decrypt(key, nonce, ad, 3, cipher, 5, tag, decoded));
    key[0] ^= 1;
    puts("Changed data rejected");

    uint8_t emptyKey[16] = {0};
    uint8_t emptyNonce[12] = {0};
    uint8_t emptyTag[] = {0x2e, 0x5b, 0x75, 0xed, 0x72, 0xcb, 0xdc, 0xf5};
    assert(ae_encrypt(emptyKey, emptyNonce, 0, 0, 0, 0, 0, tag));
    assert(memcmp(tag, emptyTag, 8) == 0);
    assert(ae_decrypt(emptyKey, emptyNonce, 0, 0, 0, 0, tag, 0));

    uint8_t longMessage[249];
    uint8_t longCipher[249];
    uint8_t longDecoded[249];
    for (int i = 0; i < 249; i++) longMessage[i] = i;
    int lengths[] = {1, 4, 249};
    for (int i = 0; i < 3; i++) {
        int length = lengths[i];
        nonce[0] = i + 1;
        assert(ae_encrypt(key, nonce, 0, 0, longMessage, length, longCipher, tag));
        assert(ae_decrypt(key, nonce, 0, 0, longCipher, length, tag, longDecoded));
        assert(memcmp(longMessage, longDecoded, length) == 0);
    }
    assert(!ae_encrypt(key, nonce, 0, 0, longMessage, 250, longCipher, tag));
    assert(!ae_decrypt(key, nonce, 0, 0, longCipher, 250, tag, longDecoded));
    puts("Message length tests passed");
}
