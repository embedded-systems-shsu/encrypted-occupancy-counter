#include "auth.h"
#include <cstdint>
#include <stdlib.h>
#include "mbed.h"
#include "nRF24L01P.h"

extern nRF24L01P my_nrf24l01p;

bool is_valid = false;
uint8_t originalChallenge[c_size];

//Returns if the connection is authenticated and correct
bool isValid(){
    return is_valid;
}





//clears authentication
void clear(){
    is_valid = false;
}





//makes the challenge
bool challange(){
    for(int i = 0; i < c_size; i++){
        originalChallenge[i] = rand() % 256;
    }

    return true;
}





//verifys the decrypted challenge.
bool verify_c(const uint8_t challenge[], int length){
    if(challenge == nullptr || length != c_size){
        return false;
    }

    bool isCorrect = true;

    for(int i = 0; i < c_size; i++){
        if(originalChallenge[i] != challenge[i]){
            isCorrect = false;
        }
    }

    return isCorrect;
}






//verifies decrypted tag
bool verify_t(const uint8_t tag[], const uint8_t expectedTag[], int length){
       if(tag == nullptr || expectedTag == nullptr||length != 8){
        return false;
    }

    bool isCorrect = true;

    for(int i = 0; i < 8; i++){
        if(tag[i] != expectedTag[i]){
            isCorrect = false;
        }
    }

    return isCorrect;

}






//starts authentication
bool startVerify(){
    clear();

    uint16_t code = Auth;

    if(!challange()){
        return false;
    }

    int sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&code),
        sizeof(code)
    );

    if(sent != sizeof(code)){
        return false;
    }

    //encryption
    uint8_t encryptedChallenge[c_size];
    uint8_t outgoingTag[8] ={0};


    //bypasses encryption to compile
    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(originalChallenge),
        c_size
    );

    if(sent != c_size){
        return false;
    }


    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(outgoingTag),
        sizeof(outgoingTag)
    );

    if(sent != sizeof(outgoingTag)){
        return false;
    }



    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    Timer timeout;
    timeout.start();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }

        wait_us(1000);
    }

    uint16_t receivedCode;

    int received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedCode),
        sizeof(receivedCode)
    );

    if(received != sizeof(receivedCode)){
        return false;
    }

    if(receivedCode != Auth){
        return false;
    }

    timeout.reset();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedChallenge[32];

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(receivedChallenge),
        sizeof(receivedChallenge)
    );

    if(!verify_c(receivedChallenge, received)){
        return false;
    }

    timeout.reset();


    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedTag[32];


    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(receivedTag),
        sizeof(receivedTag)
    );

    if(received != 8){
        return false;
    }




    uint8_t expectedTag[8];

    //Tag CALC CODE NEEDED

    if(!verify_t(receivedTag, expectedTag, received)){
        return false;
    }

    is_valid
 = true;
    return true;
}









bool receiveData(uint8_t data[], int length){

    if(!isValid()){
        return false;
    }

    if(data == nullptr || length <= 0 || length >32){
        return false;
    }

    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    Timer timeout;
    timeout.start();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint16_t receivedCode;

    int received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedCode),
        sizeof(receivedCode)
    );

    if(received != sizeof(receivedCode)){
        return false;
    }

    if(receivedCode != DATA){
        return false;
    }

    timeout.reset();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t encryptedData[32];

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(encryptedData),
        sizeof(encryptedData)
    ); 

    if(received != length){
        return false;
    }

    timeout.reset();
    
    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedTag[32];

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(receivedTag),
        sizeof(receivedTag)
    ); 

    if(received != 8){
        return false;
    }

    uint8_t expectedTag[8];

    //Tag Calc NEEDED

    if(!verify_t(receivedTag, expectedTag, received)){
        return false;
    }

    //dycrypt data and timestamp
    uint8_t ackPacket = ack;

    int sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&ackPacket),
        sizeof(ackPacket)
    );

    if(sent != sizeof(ackPacket)){
        return false;
    }



    return true;
}







//respond to authentication code.
bool respondVerify(){
    clear();

    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    Timer timeout;
    timeout.start();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }

        wait_us(1000);
    }

    uint16_t receivedCode;

    int received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedCode),
        sizeof(receivedCode)
    );

    if(received != sizeof(receivedCode)){
        return false;
    }

    if(receivedCode != Auth){
        return false;
    }

    timeout.reset();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedChallenge[32];

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(receivedChallenge),
        sizeof(receivedChallenge)
    );

    if(received != c_size){
        return false;
    }

    timeout.reset();


    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }

        wait_us(1000);
    }

    uint8_t receivedTag[32];


    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(receivedTag),
        sizeof(receivedTag)
    );

    if(received != 8){
        return false;
    }


    uint8_t expectedTag[8];
    uint8_t decryptedChallenge[c_size];
    uint8_t outgoingTag[t_size];

    //put your decrypt here for tag and challenge


    
    if(!verify_t(receivedTag,expectedTag, received)){
        return false;
    }

    uint16_t code = Auth;


    int sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&code),
        sizeof(code)
    );

    if(sent != sizeof(code)){
        return false;
    }

    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(decryptedChallenge),
        c_size
    );

    if(sent != c_size){
        return false;
    }

    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(outgoingTag),
        t_size
    );

    if(sent != t_size){
        return false;
    }


    is_valid = true;
    return true;
}






//send data code
bool sendData(uint8_t data[], int length){

    if(!isValid()){
        return false;
    }

    if(data == nullptr || length <= 0 || length > 32){
        return false;
    }


    uint16_t code = DATA;
    uint8_t encryptedData[32];
    uint8_t outgoingTag[t_size];

    //compute encryption for data and the tag


    int sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&code),
        sizeof(code)
    );

    if(sent != sizeof(code)){
        return false;
    }

    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(encryptedData),
        length
    );

    if(sent != length){
        return false;
    }

    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(outgoingTag),
        t_size
    );

    if(sent != t_size){
        return false;
    }

    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    Timer timeout;
    timeout.start();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedAck;

    int received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedAck),
        sizeof(receivedAck)
    );
    
    if(received != sizeof(receivedAck)){
        return false;
    }

    if(receivedAck != ack){
        return false;
    }

    return true;
}







bool start_keys(){
     if(!isValid()){
        return false;
    }

    uint16_t code = key;

    int sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&code),
        sizeof(code)
    );

    if(sent != sizeof(code)){
        return false;
    }

    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    Timer timeout;
    timeout.start();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint16_t receivedCode;

    int received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedCode),
        sizeof(receivedCode)
    );

    if(received != sizeof(receivedCode)){
        return false;
    }

    if(receivedCode != key){
        return false;
    }

    timeout.reset();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedKey[32];

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedKey),
        sizeof(receivedKey)
    );

    if(received != k_size){
        return false;
    }

    timeout.reset();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedTag[32];

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedTag),
        sizeof(receivedTag)
    );

    if(received != t_size){
        return false;
    }

    uint8_t expectedTag[t_size];
    uint8_t decryptedKey[k_size];
    uint8_t encryptedKey[k_size];
    uint8_t outgoingTag[t_size];


    //calculate tag and also we need to decrypt the encryptedKey


    if(!verify_t(receivedTag, expectedTag, received)){
        return false;
    }

    //re encrpt key 
    //calculate new tag
    //if failed do false


    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(encryptedKey),
        k_size
    );

    if(sent != k_size){
        return false;
    }
    
    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(outgoingTag),
        t_size
    );

    if(sent != t_size){
        return false;
    }

    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    timeout.reset();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedAck;

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedAck),
        sizeof(receivedAck)
    );

    if(received != sizeof(receivedAck)){
        return false;
    }

    if(receivedAck != ack){
        return false;
    }

    return true;
}







bool respond_keys(){
    if(!isValid()){
        return false;
    }

    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    Timer timeout;
    timeout.start();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint16_t receivedCode;

    int received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&receivedCode),
        sizeof(receivedCode)
    );
    
    if(received != sizeof(receivedCode)){
        return false;
    }

    if(receivedCode != key){
        return false;
    }

    uint16_t code = key;

    uint8_t originalKey[k_size];
    uint8_t encryptedKey[k_size];
    uint8_t outogingTag[t_size];

    //code stuff here


    int sent =  my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&code),
        sizeof(code)
    );

    if(sent != sizeof(code)){
        return false;
    }

    sent =  my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(encryptedKey),
        k_size
    );

    if(sent != k_size){
        return false;
    }

    sent =  my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(outogingTag),
        t_size
    );

    if(sent != t_size){
        return false;
    }

    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    timeout.reset();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedKey[32];

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(receivedKey),
        sizeof(receivedKey)
    );

    if(received != k_size){
        return false;
    }

    timeout.reset();

    while(!my_nrf24l01p.readable(NRF24L01P_PIPE_P0)){
        if(timeout.elapsed_time().count() >= 10000){
            return false;
        }
        wait_us(1000);
    }

    uint8_t receivedTag[32];

    received = my_nrf24l01p.read(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(receivedTag),
        sizeof(receivedTag)
    );

    if(received != t_size){
        return false;
    }

    uint8_t decryptedKey[k_size];
    uint8_t expectedTag[t_size];

    // Decrypt and calc tag

    if(!verify_t(receivedTag, expectedTag, received)){
        return false;
    }

    bool isCorrect = true;

    for(int i = 0; i < k_size; i++){
        if (originalKey[i] != decryptedKey[i]) {
            isCorrect = false;
        }
    }

    if(!isCorrect){
        return false;
    }


    uint8_t ackPacket = ack;

    sent = my_nrf24l01p.write(
        NRF24L01P_PIPE_P0,
        reinterpret_cast<char*>(&ackPacket),
        sizeof(ackPacket)
    );

    if(sent != sizeof(ackPacket)){
        return false;
    }

    return true;
}
