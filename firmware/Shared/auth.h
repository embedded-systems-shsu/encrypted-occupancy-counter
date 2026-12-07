#ifndef AUTH_H
#define AUTH_H

#include <stdint.h>

// Original protocols and function names from Hudson.
const uint16_t Auth = 0xAAAA;
const uint16_t DATA = 0xD5AB;
const uint16_t key = 0xBDEF;
const uint8_t ack = 1;
const int k_size = 16;
const int c_size = 16;
const int t_size = 8;

void auth_init(bool boardA, uint32_t bootNumber);
bool isValid();
bool is_valid();
bool sessionReady();
void clear();
bool challange();
bool verify_c(const uint8_t challenge[], int length);
bool verify_t(const uint8_t tag[], const uint8_t expectedTag[], int length);
bool startVerify();
bool respondVerify();
bool start_keys();
bool respond_keys(const uint8_t Kr[16]);
bool sendData(uint8_t data[], int length);
bool receiveData(uint8_t data[], int length);

// Encryption under the exchanged key Kr for Samuel's audio code.
bool auth_encrypt_audio(const uint8_t *ad, int adLength, const uint8_t *plain,
                        int length, uint8_t nonce[12], uint8_t *cipher, uint8_t tag[8]);
bool auth_decrypt_audio(const uint8_t *ad, int adLength, const uint8_t nonce[12],
                        const uint8_t *cipher, int length, const uint8_t tag[8], uint8_t *plain);
#endif
