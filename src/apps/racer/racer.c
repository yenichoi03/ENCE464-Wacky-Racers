#include <stdlib.h>
#include "target.h"
#include "motor.h"
#include "pwm.h"
#include "mcu.h"
#include "nrf24.h"
#include "spi.h"

#include <stdio.h>
#include <string.h>
#include "usb_serial.h"

#include "pio.h"
#include "delay.h"
#include "panic.h"

#include "motor.h"



//void init_board():
    
#define DELAY_MS 10
#define RADIO_CHANNEL 3
#define RADIO_ADDRESS 0x0123456889LL
// #define RADIO_CHANNEL 5
// #define RADIO_ADDRESS 0x0123456789LL
#define RADIO_PAYLOAD_SIZE 32

void initialise_racer(void)
{
    //disable JTAG Pins
    mcu_jtag_disable();

    //initialise the motors
    init_motors();

    // Init bumper input
    pio_config_set (BUMPER_PIO, PIO_INPUT);

    // Init LED pins
    pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_LOW);
    pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_LOW);
    pio_config_set(LED_INFO_PIO, PIO_OUTPUT_LOW);

    set_H_bridge_enable(ENABLE);
    pio_config_set (RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);

}



void extract_integers(char *rx_buffer) {
    // int32_t int1, int2;
    // int8_t byte1, byte2, byte3, byte4;
    // int8_t int1_n_flag = 0;
    // int8_t int2_n_flag = 0;
    // int8_t start_byte = 0;

    // for (i = 0; i<=3; i++) {
    //     if ((rx_buffer[i] != 0x20) && (start_byte != 0)) {
    //         start_byte = i;

    //     } 
    // }
    // byte1 = rx_buffer[0];
    // byte2 = rx_buffer[1];
    // byte3 = rx_buffer[2];
    // byte4 = rx_buffer[3];

    // if (byte1 == 0x20) {
    // }
    // printf("%s = %x, %x, %x, %x, %x, %x, %x, %x, %x\n", rx_buffer, rx_buffer[0] , rx_buffer[1], rx_buffer[2], rx_buffer[3], rx_buffer[4], rx_buffer[5], rx_buffer[6], rx_buffer[7], rx_buffer[8]);


}


int* StringToInt(char* ptr, int size)
{
    int count = 0;
    int* result = (int*)malloc(size * sizeof(int));

    int neg_flag = 0;
    int read_flag = 0;

    for (int i = 0; i < size; i++) {
        result[i] = 0;
    }

    while (*ptr != '\0') {
        //printf("%d\n", *ptr);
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

    return result;
}


int
main (void)
{
    initialise_racer();

    // Can this be moved to init?
    if (usb_serial_stdio_init () < 0) {
        panic(LED_ERROR_PIO, 3);
    }
    
    spi_cfg_t spi_cfg =
    {
        .channel = 0,
        .clock_speed_kHz = 1000,
        .cs = RADIO_CS_PIO,
        .mode = SPI_MODE_0,
        .cs_mode = SPI_CS_MODE_FRAME,
        .bits = 8
    };
    nrf24_cfg_t nrf24_cfg =
        {
            .channel = RADIO_CHANNEL,
            .address = RADIO_ADDRESS,
            .payload_size = RADIO_PAYLOAD_SIZE,
            .ce_pio = RADIO_CE_PIO,
            // If the IRQ pin is not connected, use a value of 0.
            // .irq_pio = 0,
            .irq_pio = RADIO_IRQ_PIO,
            .spi = spi_cfg,
        };
    nrf24_t *nrf;
    nrf = nrf24_init (&nrf24_cfg);
    if (! nrf) {
    panic (LED_ERROR_PIO, 2);
    }
    int* res;

    while (1)
    {

        char rx_buffer[RADIO_PAYLOAD_SIZE + 1];
        char tx_buffer[RADIO_PAYLOAD_SIZE + 1];
        uint8_t rx_bytes;

        rx_bytes = nrf24_read (nrf, rx_buffer, RADIO_PAYLOAD_SIZE);
        if (rx_bytes != 0)
        {
            rx_buffer[rx_bytes] = 0;
            printf ("%s\n", rx_buffer);
            // extract_integers(rx_buffer);
            res = StringToInt(rx_buffer, 2);
            printf("= %d %d\n", res[0], res[1]);
            pio_output_toggle (LED_STATUS_PIO);
            left_motor_control(res[0] * 10);
            right_motor_control(res[1] * 10);
        }


        if (pio_input_get(BUMPER_PIO) == 0) {
            pio_output_high (LED_ERROR_PIO);
            snprintf (tx_buffer, sizeof (tx_buffer), "T\r\n");
        } else {
            pio_output_low(LED_ERROR_PIO);
            snprintf (tx_buffer, sizeof (tx_buffer), "F\r\n");
        }

        if (! nrf24_write (nrf, tx_buffer, RADIO_PAYLOAD_SIZE)) {
            pio_output_set (LED_ERROR_PIO, 0);
        }
        else {
            pio_output_set (LED_ERROR_PIO, 1);
        }

        // delay_ms(100);

    }

    return 0;


}