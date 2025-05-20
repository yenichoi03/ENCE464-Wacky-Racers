#include <pio.h>
#include <stdbool.h> 
#include "target.h"
#include "pacer.h"
#include "mcu.h"
#include "radio.h"






//----------------------------------------------------------------------------------------------------------------------------------
// Bumper functions
//----------------------------------------------------------------------------------------------------------------------------------

void bumper_init(void) {
    // Init bumper input
    pio_config_set (BUMPER_PIO, PIO_INPUT);
}


void check_bumper_collision(int *bumper_flag) {//, char* bumper_tx_buffer, uint buffer_len) {

   if (pio_input_get(BUMPER_PIO) == 0) {
        //pio_output_high (LED_ERROR_PIO);
        *bumper_flag = 1;
        // snprintf (bumper_tx_buffer, buffer_len, "T\r\n");
    } else {
        // pio_output_low(LED_ERROR_PIO);
        // *bumper_flag = 0;
        // snprintf (bumper_tx_buffer, buffer_len, "F\r\n");
    }
}


void toggle_bool(bool* flag) {
    if (*flag) {
        *flag = 0;
    } else {
        *flag = 1;
    }
}


void sleep_button_check(bool *sleep_flag, bool *sleep_button_press, bool *change_ready, void (*sleep_activate)(void), void (*sleep_deactivate)(void)) {
    
    if (!pio_input_get (BUTTON_PIO)) {
        if (*sleep_button_press) {
            
            if (*change_ready) {
                *change_ready = 0;
                toggle_bool(sleep_flag);

                if (*sleep_flag) {
                    sleep_activate();
                } else {
                    sleep_deactivate();
                }
            }
            
        } else {
            
            *sleep_button_press = 1;
        }

    } else {
        *sleep_button_press = 0;
        *change_ready = 1;
    }

}


uint8_t read_radio_channel_select(void) {
    
    //encoded state of the switches
    // uint8_t chanel_sel_index = 0;
    // uint8_t chanel_sel = 0;


    // if (pio_input_get(BUTTON_PIO)) {
    //     chanel_sel_index = chanel_sel_index + 2;
    // }

    // if (pio_input_get (BUTTON_PIO)) {
    //     chanel_sel_index = chanel_sel_index + 1;
    // }


    // // set the channel to match selected index
    // if (chanel_sel_index == 0) {
    //     chanel_sel = RADIO_CHANNEL_0;
    // } else if (chanel_sel_index == 1) {
    //     chanel_sel = RADIO_CHANNEL_1;
    // } else if (chanel_sel_index == 2) {
    //     chanel_sel = RADIO_CHANNEL_2;
    // } else {
    //     chanel_sel = RADIO_CHANNEL_3;
    // }
    
    pio_config_set(RADIO_CE_PIO, PIO_OUTPUT_HIGH); // Should this be in init fn too?
    // uint8_t radio_channel = 1 
    switch (pio_input_get(RADIO_CHANNEL_SWITCH_1) <<1 | pio_input_get(RADIO_CHANNEL_SWITCH_2)) {
        case 0:
            return RADIO_CHANNEL_0;
        case 1:
            return RADIO_CHANNEL_1;
        case 2:
            return RADIO_CHANNEL_2;
        default:
            return RADIO_CHANNEL_3;
    }
    panic (LED_ERROR_PIO, 20);
    return RADIO_CHANNEL_0;
}



void LED_display_status(int power_insuffisient_flag, int bumper_flag) {
    // blink LED 
    static bool flash_state = 0;
    if (bumper_flag) {
        if (flash_state) {
            flash_state = 0;
            pio_output_high(LED_STATUS_PIO);
            pio_output_high(LED_INFO_PIO);
            pio_output_high(LED_ERROR_PIO);
        } else {
            flash_state = 1;
            pio_output_low(LED_STATUS_PIO);
            pio_output_low(LED_INFO_PIO);
            pio_output_low(LED_ERROR_PIO);
        }
    } else if (power_insuffisient_flag) {

        // Init LED pins
        // pio_output_high (LED_STATUS_PIO);
        // pio_output_high(LED_INFO_PIO);
        // delay_ms(200);
        pio_output_toggle (LED_ERROR_PIO);
    } else {
        // pio_output_high(LED_STATUS_PIO);
        // pio_output_high(LED_INFO_PIO);
        // pio_output_high(LED_ERROR_PIO);
    }
}


void set_all_LED(bool state) {
    if (state) {
        pio_output_low(LED_STATUS_PIO);
        pio_output_low(LED_INFO_PIO);
        pio_output_low(LED_ERROR_PIO);
    } else {
        pio_output_high(LED_STATUS_PIO);
        pio_output_high(LED_INFO_PIO);
        pio_output_high(LED_ERROR_PIO);
        
    }
}