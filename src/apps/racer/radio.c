#include <stdlib.h>
#include <stdbool.h> 

#include "nrf24.h"
#include "nrf24.h"
#include "pio.h"
#include "spi.h"
#include "pacer.h"
#include "stdio.h"
#include "delay.h"
#include "panic.h"

#include "nrf24.h"
#include "spi.h"
#include "usb_serial.h"
#include "pio.h"
#include "delay.h"
#include "panic.h"

//user defined
#include "radio.h"



//void init_board():
    
#define DELAY_MS 10

//delete later
// #define RADIO_ADDRESS 0x0123456889LL


// #define RADIO_CHANNEL 5
// #define RADIO_ADDRESS 0x0123456789LL
#define RADIO_PAYLOAD_SIZE 32


//define frequencies to carry out procceses
#define RADIO_RECEVE_FREQ 50
#define RADIO_TRANSMIT_FREQ 10
#define MOTOR_SET_FREQ 50
#define BUMPER_CHECK_FREQ 10  



// nrf24_t* init_radio(spi_cfg_t spi_cfg, nrf24_cfg) {
//     pio_config_set(RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);
//     nrf24_t *nrf = nrf24_init (&nrf24_cfg);

//     return nrf;
// }


// const spi_cfg_t spi_cfg = {
//     .channel = RADIO_CHANNEL_0,
//     .clock_speed_kHz = 1000,
//     .cs = RADIO_CS_PIO,
//     .mode = SPI_MODE_0,
//     .cs_mode = SPI_CS_MODE_FRAME,
//     .bits = 8
// };
// static nrf24_cfg_t nrf24_cfg = {
//     .channel = 0,
//     .address = RADIO_ADDRESS,
//     .payload_size = RADIO_PAYLOAD_SIZE,
//     .ce_pio = RADIO_CE_PIO,
//     // If the IRQ pin is not connected, use a value of 0.
//     // .irq_pio = 0,
//     .irq_pio = RADIO_IRQ_PIO,
//     .spi = spi_cfg,
// };





void StringToInt(char* ptr, int* result, int size)
{
    int count = 0;
    // int* result = (int*)malloc(size * sizeof(int));

    int neg_flag = 0;
    int read_flag = 0;

    for (int i = 0; i < size; i++) {
        result[i] = 0;
    }

    while ((*ptr != '\0') && (count < size)) {
        if ((*ptr >=48) && (*ptr <= 57)) {
            read_flag = 1;
            result[count] = (result[count] * 10) + (*ptr - 48);
            //printf("so far %d", result[count]);
        }
        if ((*ptr == 45) && (read_flag == 0)) {
            neg_flag = 1;
        }
        if (*ptr == 32) {
            if (read_flag == 1) {
                // printf("tester");
                if (neg_flag == 1) {
                    result[count] = result[count] * -1;
                }
                count++;
            }
            neg_flag = 0;
            read_flag = 0;
               
            //printf("new");
        }
        ptr++;

    }

    if (neg_flag == 1) {
        result[count] = result[count] * -1;
    }

    // return result;
}







//--------------------------------------------------------------------------------remove malloc later-------------------------------------
// int* StringToInt(char* ptr, int size)
// {
//     int count = 0;
//     int* result = (int*)malloc(size * sizeof(int));

//     int neg_flag = 0;
//     int read_flag = 0;

//     for (int i = 0; i < size; i++) {
//         result[i] = 0;
//     }

//     while (*ptr != '\0') {
//         //printf("%d\n", *ptr);
//         if ((*ptr >=48) && (*ptr <= 57)) {
//             read_flag = 1;
//             result[count] = (result[count] * 10) + (*ptr - 48);
//             //printf("so far %d", result[count]);
//         }
//         if ((*ptr == 45) && (read_flag == 0)) {
//             neg_flag = 1;
//         }
//         if (*ptr == 32) {
//             if (read_flag == 1) {
//                 if (neg_flag == 1) {
//                     result[count] = result[count] * -1; 
//                 }
//                 count++;
//             }
//             neg_flag = 0;
//             read_flag = 0;
                
//         }
//         ptr++;

//     }

//     if (neg_flag == 1) {
//         result[count] = result[count] * -1; 
//     }

//     return result;
// }






void radio_init(nrf24_t *nrf) {
    

    // nrf = nrf24_init (&nrf24_cfg);

}





void radio_tx(nrf24_t *nrf, char *tx_buffer) {
    // if (!nrf24_write (nrf, tx_buffer, RADIO_PAYLOAD_SIZE)) {
    //     pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_LOW);
    //     delay_ms(200); 
    //     pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_HIGH);
    // }
    // else {
    //     pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_LOW);
    //     delay_ms(200); 
    //     pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_HIGH);
    //     // pio_output_set (LED_INFO_PIO, 1);
    // }
}


void radio_change_channel(nrf24_t *nrf, uint8_t channel) {
    // nrf24_cfg.channel = nrf24_set_channel(nrf, 0);//channel);
}