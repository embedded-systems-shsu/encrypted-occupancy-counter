#ifndef AUTH_H
#define AUTH_H

#include <stdint.h>


const uint16_t Auth = 0b1010101010101010;
const uint16_t data = 0b1101010110101011;
const uint16_t key = 0b1011110111101111;
const uint8_t ack = 1;

const int k_size = 16;
const int c_size = 16;
const int t_size = 8;




bool is_valid();
bool challange();
void clear();
bool verify_c(const uint8_t challenge[], int length);
bool verify_t(const uint8_t tag[], const uint8_t expectedTag[] ,int length);
bool startVerify();
bool receiveData(uint8_t data[], int length);
bool respondVerify();
bool sendData(uint8_t data[], int length);
bool start_keys();
bool respond_keys();

#endif
