//main.cpp file+++++++++++++++++++++++++++++++++++++++++
#include "mbed.h"
#include "nRF24L01P.h"

DigitalIn optoSensor(p11);
PwmOut buzzer(p25);
// first 8 pins are A-DP, last 4 pins are digit select 1-4
BusOut sevenSeg(p13, p14, p15, p16, p17, p18, p19, p20, p21, p22, p23, p24);
nRF24L01P my_nrf24l01p(p5, p6, p7, p8, p9, p10);    // mosi, miso, sck, csn, ce, irq
//pin used by frdm k64f platform
//DigitalOut myled1(LED1);
//DigitalOut myled2(LED2);
int TrCounter = 0;
int main() {

    // The nRF24L01+ supports transfers from 1 to 32 bytes, but Sparkfun's
    //  "Nordic Serial Interface Board" (http://www.sparkfun.com/products/9019)
    //  only handles 4 byte transfers in the ATMega code.

#define TRANSFER_SIZE   24
    char txData[TRANSFER_SIZE], rxData[TRANSFER_SIZE];
    int txDataCnt = 0;
    int rxDataCnt = 0;
    my_nrf24l01p.powerUp();
    my_nrf24l01p.setRfOutputPower(-6);
    my_nrf24l01p.setTxAddress((0x1F22676D90), DEFAULT_NRF24L01P_ADDRESS_WIDTH);
    my_nrf24l01p.setRxAddress((0x1F22676D90), DEFAULT_NRF24L01P_ADDRESS_WIDTH);
    my_nrf24l01p.setAirDataRate(2000);
    // Display the (default) setup of the nRF24L01+ chip
    printf("nRF24L01+ Frequency    : %d MHz\r\n", my_nrf24l01p.getRfFrequency());
    printf("nRF24L01+ Output power : %d dBm\r\n", my_nrf24l01p.getRfOutputPower());
    printf("nRF24L01+ Data Rate    : %d kbps\r\n", my_nrf24l01p.getAirDataRate());
    printf("nRF24L01+ TX Address   : 0x%010llX\r\n", my_nrf24l01p.getTxAddress());
    printf("nRF24L01+ RX Address   : 0x%010llX\r\n", my_nrf24l01p.getRxAddress());
    my_nrf24l01p.setTransferSize(TRANSFER_SIZE);
    my_nrf24l01p.setReceiveMode();
    my_nrf24l01p.enable();

    //2000 Hz
    buzzer.period_us(500);
    //50% duty cycle
    buzzer.write(0.5);

    // Test digit 1
    sevenSeg = 0b000101111111;
    ThisThread::sleep_for(1000ms);

    // Test digit 2
    sevenSeg = 0b001001111111;
    ThisThread::sleep_for(1000ms);

    // Test digit 3
    sevenSeg = 0b010001111111;
    ThisThread::sleep_for(1000ms);

    // Test digit 4
    sevenSeg = 0b100001111111;
    ThisThread::sleep_for(1000ms);

    // Turn display off
    sevenSeg = 0;

    // Turn annoying buzzer off
    buzzer = 0.0;

    while (1) {

        // If we've received anything over the host serial link...
        txData[0] = 'A';
        txData[1] = 'B';
        txData[2] = 'C';
        txData[3] = 'D';

        txData[4] = 'E';
        txData[5] = 'F';
        txData[6] = 'G';
        txData[7] = 'H';

        txData[8] = 'I';
        txData[9] = 'J';
        txData[10] = 'K';
        txData[11] = 'L';

        txData[12] = 'M';
        txData[13] = 'N';
        txData[14] = 'O';
        txData[15] = 'P';

        txData[16] = 'Q';
        txData[17] = 'R';
        txData[18] = 'S';
        txData[19] = 'T';

        txData[20] = 'U';
        txData[21] = 'V';
        txData[22] = 'W';
        txData[23] = 'X';

        txDataCnt = 24;

        // ...add it to the transmit buffer
       // If the transmit buffer is full
        if (txDataCnt >= sizeof(txData))
        {
            // Send the transmitbuffer via the nRF24L01+

            TrCounter = my_nrf24l01p.write(NRF24L01P_PIPE_P0, txData, txDataCnt);
            // wait_us(500000);
            printf("sending data of size %d\n", TrCounter);
            //Toggle LED1 (to help debug Host -> nRF24L01+ communication)
           // myled1 = !myled1;
        }

        // If we've received anything in the nRF24L01+...
        if (my_nrf24l01p.readable()) {
            // ...read the data into the receive buffer
            rxDataCnt = my_nrf24l01p.read(NRF24L01P_PIPE_P0, rxData, sizeof(rxData));
            printf("receiving data of size: %d", rxDataCnt);
            // Display the receive buffer contents via the host serial link
            printf(", Data=");
            for (int i = 0; rxDataCnt > 0; rxDataCnt--, i++) printf("%c", rxData[i]);
            printf("\n");
            //myled2 = !myled2;
        }

        if (optoSensor == 0) {
            printf("no object detected\n");
        }
        else {
            printf("object detected!\n");
        }

        ThisThread::sleep_for(100ms);
    }
}