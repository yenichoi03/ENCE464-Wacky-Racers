#ifndef GENERAL_C
#define GENERAL_C



#include <pio.h>
#include "mcu.h"
#include "sysclock.h"
#include "usb_serial.h"
#include "target.h"
#include "pacer.h"
#include "ledtape.h"
#include "ledbuffer.h"
#include "adc.h"
#include "delay.h"




//-----------------------------------------
//schenuler constants
#define LED_FLASH_RATE 2

//-----------------------------------------
//ADC constants
#define V_CHECK_ADC_THRESHOLD 2500 //#define V_CHECK_ADC_THRESHOLD 2465

//-----------------------------------------
//LED Tape constants
#define NUM_LEDS 22



//-----------------------------------------
//flags

// //battery state flags
// static int power_insuffisient_flag = 0;
// static int previous_power_state = 1;







//----------------------------------------------------------------------------------------------------------------------------------
// ADC handeling (voltage check)
//----------------------------------------------------------------------------------------------------------------------------------
// static const adc_cfg_t adc_cfg =
// {
//     .bits = 12,
//     .channels = BIT(ADC_CHANNEL_1),
//     .trigger = ADC_TRIGGER_SW,
//     .clock_speed_kHz = 1000
// };

void initialise_adc(adc_cfg_t *adc_cfg, adc_t *adc) {
    adc_cfg_t adc_cfg_temp =
    {
        .bits = 12,
        .channels = BIT(ADC_CHANNEL_1),
        .trigger = ADC_TRIGGER_SW,
        .clock_speed_kHz = 1000
    };

    *adc_cfg = adc_cfg_temp;

    *adc = adc_init (adc_cfg);
}


void check_batt_voltage(void (*lv_handle_func)(void), void (*hv_handle_func)(void), adc_t *adc, int *power_insuffisient_flag, int *previous_power_state) {

    //data to store adc reading in
    uint16_t data[1];

    
    adc_read (*adc, data, sizeof(data));

    //checks that there is sufficient battery voltage (>= 5V)
    if (data[0] <= V_CHECK_ADC_THRESHOLD) {
        *power_insuffisient_flag = 1;
        printf("LOW POWER %d", *power_insuffisient_flag);
        delay_ms(5);
        // lv_handle_func();
        if (*previous_power_state == 1) {
            *previous_power_state = 0;
            lv_handle_func();
        }    
    } else {
        *power_insuffisient_flag = 0;
        // hv_handle_func();
        if (*previous_power_state == 0) {
            *previous_power_state = 1;
            pio_output_high(LED_ERROR_PIO);
            hv_handle_func();
        }
    }

}




//----------------------------------------------------------------------------------------------------------------------------------
// LED Tape functions
//----------------------------------------------------------------------------------------------------------------------------------


//Note:
// ledbuffer_set(leds_l, 0, 255, 0, 0); //Red
// ledbuffer_set(leds_l, 1, 255, 0, 128); //Rose
// ledbuffer_set(leds_l, 2, 255, 0, 255); //Magenta
// ledbuffer_set(leds_l, 3, 128, 0, 255); //Violate
// ledbuffer_set(leds_l, 4, 0, 0, 255); //Blue
// ledbuffer_set(leds_l, 5, 0, 128, 255); //Azure
// ledbuffer_set(leds_l, 6, 0, 255, 255); //Cyan
// ledbuffer_set(leds_l, 7, 0, 255, 128); // Spring green
// ledbuffer_set(leds_l, 8, 0, 255, 0); //green
// ledbuffer_set(leds_l, 9, 128, 255, 0); //charatuse
// ledbuffer_set(leds_l, 10, 255, 255, 0); // yellow
// ledbuffer_set(leds_l, 11, 255, 128, 0); // orange




// static ledbuffer_t *leds_loc;


// void init_racer_led_tape(ledbuffer_t *leds) {
//     // leds = ledbuffer_init (LEDTAPE_PIO, NUM_LEDS);
//     // leds_loc = ledbuffer_init (LEDTAPE_PIO, NUM_LEDS);
//     leds = ledbuffer_init (LEDTAPE_PIO, NUM_LEDS);
// }


void set_led_buffer_normal(ledbuffer_t *leds_l) {
    static int count = 0;
    // static bool blue = false;

    

    if (count++ == NUM_LEDS){
        
        // wait for a revolution
        ledbuffer_clear(leds_l);
        if (1)
        {
            for (uint8_t i = 0; i <NUM_LEDS; i++) {
                uint8_t red = 0;
                uint8_t green = 0;
                uint8_t blue = 0;

                //decide red
                if ((i + 2) % 12 < 5) {
                    red = 255;
                } else if ((i % 12 == 9) || (i %12 == 3)) {
                    red = 128;
                }

                //decide green
                if ((i + 6) % 12 < 5) {
                    green = 255;
                } else if ((i % 12 == 5) || (i %12 == 11)) {
                    green = 128;
                }

                //decide blue
                if ((i + 10) % 12 < 5) {
                    blue = 255;
                } else if ((i % 12 == 1) || (i %12 == 7)) {
                    blue = 128;
                }

                ledbuffer_set(leds_l, i, red, green, blue);
            }
            
        }
        else
        {
            ledbuffer_set(leds_l, 0, 255, 0, 0);
            ledbuffer_set(leds_l, NUM_LEDS / 2, 255, 0, 0);
        }
        // blue = !blue;
        count = 0;
    }
    
    ledbuffer_write (leds_l);
    ledbuffer_advance (leds_l, 1);
    
}




//------------------------------------------------------
//flash red LED's on and off
void set_led_buffer_warning(ledbuffer_t *leds_l) {
    static int count = 0;
    static bool blue = false;

    

    if (count++ == (NUM_LEDS / 4)){
        
        // wait for a revolution
        ledbuffer_clear(leds_l);
        if (blue)
        {
            for (uint8_t i = 0; i <NUM_LEDS; i++) {
                ledbuffer_set(leds_l, i, 128, 0, 0);
            }
            
            // ledbuffer_set(leds_l, NUM_LEDS / 2, 0, 0, 255);
        }
        else
        {
            for (uint8_t i = 0; i <NUM_LEDS; i++) {
                ledbuffer_set(leds_l, i, 0, 0, 0);
            }
        }
        blue = !blue;
        count = 0;
    }
    
    ledbuffer_write (leds_l);
    ledbuffer_advance (leds_l, 1);
    
}

void clear_led_buff(ledbuffer_t *leds_l) {
    ledbuffer_clear(leds_l);
}




#endif