#include <stdlib.h>
#include "target.h"
#include "motor.h"
#include "pwm.h"
#include "mcu.h"
#include "nrf24.h"
#include "spi.h"
#include "adc.h"

#include <stdio.h>
#include <string.h>
#include "usb_serial.h"

#include "pio.h"
#include "delay.h"
#include "panic.h"

#include "motor.h"



//void init_board():
    
#define DELAY_MS 10
#define RADIO_CHANNEL_1 1
#define RADIO_CHANNEL_2 2
#define RADIO_CHANNEL_3 3
#define RADIO_CHANNEL_4 4
//delete later
#define RADIO_ADDRESS 0x0123456889LL


// #define RADIO_CHANNEL 5
// #define RADIO_ADDRESS 0x0123456789LL
#define RADIO_PAYLOAD_SIZE 32
//#define V_CHECK_ADC_THRESHOLD 2465
#define V_CHECK_ADC_THRESHOLD 2500



//radio channels

// typedef enum radio_channels {
//     set_radio_channel_1 = RADIO_CHANNEL_1,
//     set_radio_channel_2 = RADIO_CHANNEL_2,
//     set_radio_channel_3 = RADIO_CHANNEL_3,
//     set_radio_channel_4 = RADIO_CHANNEL_4
// } radio_channel;



static const adc_cfg_t adc_cfg =
{
    .bits = 12,
    .channels = BIT(ADC_CHANNEL_1),
    .trigger = ADC_TRIGGER_SW,
    .clock_speed_kHz = 1000
};

static int power_insuffisient_flag = 0;
static int previous_power_state = 1;

// //bumper sensor flag
static int bumper_flag = 0;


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

    //set radio channel select switches to input
    pio_config_set (RADIO_CHANNEL_SWITCH_1, PIO_PULLUP);
    pio_config_set (RADIO_CHANNEL_SWITCH_1, PIO_PULLUP);

}



void dissable_high_power_draw(void){
    
    //when below 5V (2500 on adc)

    //dissable H-Bridge
    pio_config_set (H_BRIDGE_ENABLE, PIO_OUTPUT_LOW);

    // dissable the radio
    pio_config_set(RADIO_CE_PIO, PIO_OUTPUT_LOW);

    //dissable the radio power
    pio_config_set (RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_LOW);

    // disable the dasterdly
    //pio_config_set(LED_INFO_PIO, PIO_OUTPUT_HIGH);
}

void enable_high_power_draw(void){
    
    //when below 5V (2500 on adc)

    //dissable H-Bridge
    pio_config_set (H_BRIDGE_ENABLE, PIO_OUTPUT_HIGH);

    // dissable the radio
    pio_config_set(RADIO_CE_PIO, PIO_OUTPUT_HIGH);

    //dissable the radio power
    pio_config_set (RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);

}

int get_radio_channel(void) {
    pio_config_set(RADIO_CE_PIO, PIO_OUTPUT_HIGH);
    return 1;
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

    //initialise adc
    adc_t adc;

    adc = adc_init (&adc_cfg);
    if (! adc)
        panic (LED_ERROR_PIO, 1);

    // Can this be moved to init?
    if (usb_serial_stdio_init () < 0) {
        panic(LED_ERROR_PIO, 3);
    }
    
    // Voltage Check
    // adc_t adc;
    // adc = adc_init(&adc_cfg);
    // if (! adc)
    //     panic(LED_ERROR_PIO, 3);

    
    // radio_channel channel = set_radio_channel_1;

    // Radio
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
            .channel = 0,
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
        uint16_t data[1];

        char rx_buffer[RADIO_PAYLOAD_SIZE + 1];
        char tx_buffer[RADIO_PAYLOAD_SIZE + 1];
        uint8_t rx_bytes;

        //checks that there is sufficient battery voltage (>= 5V)
        adc_read (adc, data, sizeof (data));
        if (data[0] <= V_CHECK_ADC_THRESHOLD) {
            power_insuffisient_flag = 1;
            printf("LOW POWER %d", power_insuffisient_flag);
            dissable_high_power_draw();
            // if (previous_power_state == 1) {
            //     previous_power_state = 0;
            //     dissable_high_power_draw();
            // }    
        } else {
            power_insuffisient_flag = 0;
            enable_high_power_draw();
            // if (previous_power_state == 0) {
            //     previous_power_state = 1;
            //     enable_high_power_draw();
            // }
        }

        // blink LED 
        if (((power_insuffisient_flag) || (bumper_flag)) ){
            // Init LED pins
            pio_output_low (LED_STATUS_PIO);
            pio_output_low(LED_INFO_PIO);
            delay_ms(20);
            pio_output_toggle (LED_ERROR_PIO);
        }

        rx_bytes = nrf24_read (nrf, rx_buffer, RADIO_PAYLOAD_SIZE);
        if (rx_bytes != 0)
        {
            rx_buffer[rx_bytes] = 0;
            printf ("%s\n", rx_buffer);
            res = StringToInt(rx_buffer, 2);
            printf("= %d %d\n", res[0], res[1]);
            pio_output_toggle (LED_STATUS_PIO);
            left_motor_control(res[0] * 10);
            right_motor_control(res[1] * 10);
        }


        
        if (pio_input_get(BUMPER_PIO) == 0) {
            //pio_output_high (LED_ERROR_PIO);
            bumper_flag = 1;
            snprintf (tx_buffer, sizeof (tx_buffer), "T\r\n");
        } else {
            // pio_output_low(LED_ERROR_PIO);
            bumper_flag = 0;
            snprintf (tx_buffer, sizeof (tx_buffer), "F\r\n");
        }

        if (! nrf24_write (nrf, tx_buffer, RADIO_PAYLOAD_SIZE)) {
            pio_output_set (LED_INFO_PIO, 0);
        }
        else {
            pio_output_set (LED_INFO_PIO, 1);
        }


        // uint16_t data[1];
        // adc_read(adc, data, sizeof (data));
        // if (data[0] < V_CHECK_ADC_THRESHOLD){
        //     pio_output_toggle (LED_ERROR_PIO);
        // } else {
        //     pio_output_high (LED_ERROR_PIO);
        // }
        // // delay_ms(100);

    }

    return 0;


}