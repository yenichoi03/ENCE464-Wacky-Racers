#include <stdlib.h>
#include <stdbool.h> 
#include "target.h"
#include "motor.h"
#include "pwm.h"
#include "mcu.h"
#include "cpu.h"
#include "pacer.h"
#include "nrf24.h"
#include "spi.h"
#include "adc.h"
#include "ledbuffer.h"
#include "sysclock.h"

#include <stdio.h>
#include <string.h>
#include "usb_serial.h"

#include "pio.h"
#include "delay.h"
#include "panic.h"

#include "motor.h"
#include "radio.h"
#include "racer_io.h"
// #include "general.h"



    
#define DELAY_MS 10
// #define RADIO_CHANNEL 5
// #define RADIO_ADDRESS 0x0123456789LL
#define RADIO_CHANNEL 1
#define RADIO_ADDRESS 0x0123456889LL
#define RADIO_PAYLOAD_SIZE 32

#define PACER_RATE 400
#define SLEEP_REQ_CHECK_FREQ 4
#define SLEEP_PERIOD 5
#define MOTOR_SET_FREQ 50
#define BUMPER_CHECK_FREQ 10  
#define BATT_VOLTAGE_CHECK_FREQ 10
#define LED_TAPE_UPDATE_FREQ 10//30
#define LED_FLASH_RATE 2

#define V_CHECK_ADC_THRESHOLD 2500 //#define V_CHECK_ADC_THRESHOLD 2465

ledbuffer_t *led_tape;
adc_cfg_t adc_cfg;
adc_t adc;
static bool sleep_flag = 0;
static bool sleep_button_press_flag = 0;
static bool sleep_button_relesed = 1;
static bool LED_tape_enable = 1;
static int bumper_flag = 0;
static int power_insuffisient_flag = 0;
static int previous_power_state = 1;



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

void sleep_mode_enable(void) {

    //dissable all high power devices
    dissable_high_power_draw();
    pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_LOW);

    //set all the leds to be off
    set_all_LED(0);


}

void sleep_mode_disable(void) {

    //enable all high power devices
    enable_high_power_draw();
    //pio_config_set (LED_INFO_PIO, PIO_OUTPUT_LOW);

    set_all_LED(0);
}


/* This is periodically called from an interrupt service routine so
   care is required if use shared variables.  */
static void heartbeat (void)
{
    static uint sleep_mode_ticks = 0;
    sleep_mode_ticks++;
    if (sleep_mode_ticks >= SYSCLOCK_HZ / SLEEP_REQ_CHECK_FREQ) {
        pio_output_toggle (LED_ERROR_PIO);
        sleep_button_check(&sleep_flag, &sleep_button_press_flag, &sleep_button_relesed, sleep_mode_enable, sleep_mode_disable);
        sleep_mode_ticks = 0;
    }
}

void check_batt_voltage(void (*lv_handle_func)(void), void (*hv_handle_func)(void), adc_t *adc, int *power_insuffisient_flag, int *previous_power_state) {

    //data to store adc reading in
    uint16_t data[1];

    
    adc_read (*adc, data, sizeof(data));

    //checks that there is sufficient battery voltage (>= 5V)
    if (data[0] <= V_CHECK_ADC_THRESHOLD) {
        *power_insuffisient_flag = 1;
        printf("LOW POWER %d", *power_insuffisient_flag);
        dissable_high_power_draw();
        if (*previous_power_state == 1) {
            *previous_power_state = 0;
            dissable_high_power_draw();
        }    
    } else {
        *power_insuffisient_flag = 0;
        enable_high_power_draw();
        if (*previous_power_state == 0) {
            *previous_power_state = 1;
            pio_output_high(LED_ERROR_PIO);
            enable_high_power_draw();
        }
    }

}

void initialise_racer(void)
{
    sysclock_init ();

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
    pio_config_set (RADIO_CHANNEL_SWITCH_2, PIO_PULLUP);

    // Configure sleep button PIO as input with pullup. 
    pio_config_set (BUTTON_PIO, PIO_PULLUP);

    //initialise the LED Tape Buffer
    led_tape = ledbuffer_init (LEDTAPE_PIO, 22);

    //initialise the interupt handler
    sysclock_callback (heartbeat);

}


int
main (void)
{
    initialise_racer();

    // Can this be moved to init?
    if (usb_serial_stdio_init () < 0) {
        panic(LED_ERROR_PIO, 3);
    }
    
    uint8_t radio_channel = read_radio_channel_select();
    // printf("Channel %d", radio_channel);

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
            .channel = radio_channel,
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

    int res[2] = {0, 0};
    static uint sleep_ticks = 0;    
    static uint ticks = 0;
    static uint LED_flash_ticks = 0;
    static uint LED_signal_ticks = 0;
    static uint LED_tape_ticks = 0;
    static uint batt_tick = 0;
    static uint bumper_pause_count = 0;

    while (1)
    {
        // pacer_wait ();
        if (sleep_flag) {
            cpu_wfi ();
        } else {

        sleep_ticks++;
        if (sleep_ticks >= PACER_RATE / SLEEP_REQ_CHECK_FREQ) {

            // check wether sleep mode has been enabled
            sleep_button_check(&sleep_flag, &sleep_button_press_flag, &sleep_button_relesed, sleep_mode_enable, sleep_mode_disable);

            //re-set sleep mode ticks
            sleep_ticks = 0;
        }


        // ----- Radio Tx/Rx -----
        char rx_buffer[RADIO_PAYLOAD_SIZE + 1];
        char tx_buffer[RADIO_PAYLOAD_SIZE + 1];
        uint8_t rx_bytes;

        rx_bytes = nrf24_read (nrf, rx_buffer, RADIO_PAYLOAD_SIZE);
        if (rx_bytes != 0)
        {
            rx_buffer[rx_bytes] = 0;
            // printf ("%s\n", rx_buffer);
            StringToInt(rx_buffer, res, 2);
            printf("%d %d\n", res[0], res[1]);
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


        LED_signal_ticks++;
        batt_tick++;

        //----------------------------------------------------------------------------------------
        // flash normal LED
        //----------------------------------------------------------------------------------------
        if ((!power_insuffisient_flag) && (!bumper_flag)) {

            LED_flash_ticks++;

            if (LED_flash_ticks >= SYSCLOCK_HZ / LED_FLASH_RATE / 2)
            {
                LED_flash_ticks = 0;

                /* Toggle LED.  */
                pio_output_toggle (LED_STATUS_PIO);
            }
        } else if (power_insuffisient_flag) {
            pio_output_high(LED_STATUS_PIO);
        }
        

        // //----------------------------------------------------------------------------------------
        // //increment paused period for bumper contact
        // //----------------------------------------------------------------------------------------
        // if (bumper_flag) {
        //     if (bumper_pause_count >= (SLEEP_PERIOD * PACER_RATE) / 2) {
        //         bumper_pause_count = 0;
        //         bumper_flag = 0;
        //         set_all_LED(0);
        //     }
        //     bumper_pause_count++;
        // }


        // // //----------------------------------------------------------------------------------------
        // // //check battery voltage level
        // // //----------------------------------------------------------------------------------------

        // if (batt_tick >= PACER_RATE/ BATT_VOLTAGE_CHECK_FREQ) {

        //     batt_tick = 0;

        //     // checks there is sufficient battery voltage
        //     check_batt_voltage(dissable_high_power_draw, enable_high_power_draw, &adc, &power_insuffisient_flag, &previous_power_state); 
        // }

        // //----------------------------------------------------------------------------------------
        // // check for bumper collision
        // //----------------------------------------------------------------------------------------

        // if (ticks >= PACER_RATE/ BUMPER_CHECK_FREQ) {
            
            
        //     check_bumper_collision(&bumper_flag);//, tx_buffer, sizeof(tx_buffer));
            
            
            
        // //     // snprintf (tx_buffer, sizeof(tx_buffer), "T\r\n");

        // }


        }
    }

    return 0;


}