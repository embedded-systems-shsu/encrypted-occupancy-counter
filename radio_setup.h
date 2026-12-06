#ifndef RADIO_SETUP_H
#define RADIO_SETUP_H

#include "nRF24L01P.h"
#include "packet.h"

inline void setupRadio(nRF24L01P &radio) {
    radio.powerUp();
    radio.setRfOutputPower(-6);
    radio.setTxAddress(0x1F22676D90ULL, DEFAULT_NRF24L01P_ADDRESS_WIDTH);
    radio.setRxAddress(0x1F22676D90ULL, DEFAULT_NRF24L01P_ADDRESS_WIDTH);
    radio.setAirDataRate(2000);
    radio.setTransferSize(sizeof(Packet));
    radio.setReceiveMode();
    radio.enable();
}

inline bool sendPacket(nRF24L01P &radio, Packet &packet) {
    return radio.write(NRF24L01P_PIPE_P0, reinterpret_cast<char *>(&packet), sizeof(packet)) == sizeof(packet);
}

inline bool receivePacket(nRF24L01P &radio, Packet &packet) {
    if (!radio.readable()) return false;
    return radio.read(NRF24L01P_PIPE_P0, reinterpret_cast<char *>(&packet), sizeof(packet)) == sizeof(packet);
}

#endif
