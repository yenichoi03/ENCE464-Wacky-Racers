
#ifndef RADIO_H
#define RADIO_H


#include <stdlib.h>
#include <stdbool.h> 

#include "spi.h"


#include "nrf24.h"
#include "spi.h"
#include "usb_serial.h"
#include "pio.h"
#include "delay.h"
#include "panic.h"

// void init_radio(void);
// void enable_radio(void);
// void disable_radio(void);
// void send_radio(void);
// void receive_radio(void);


#define RADIO_CHANNEL_0 0
#define RADIO_CHANNEL_1 1
#define RADIO_CHANNEL_2 2
#define RADIO_CHANNEL_3 3
#define RADIO_CHANNEL_4 4

// typedef enum channel {
//     channel_0 = RADIO_CHANNEL_0,
//     channel_1 = RADIO_CHANNEL_1,
//     channel_2 = RADIO_CHANNEL_2,
//     channel_3 = RADIO_CHANNEL_3
// } radio_channel;





void StringToInt(char* ptr, int* result, int size);
void radio_init(nrf24_t *nrf);
void radio_tx(nrf24_t *nrf, char *tx_buffer);
void radio_change_channel(nrf24_t *nrf, uint8_t channel);
uint8_t read_radio_channel_select(void);

#endif