#ifndef GENERAL_C
#define GENERAL_C



#include <pio.h>
#include "mcu.h"
#include "sysclock.h"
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


// void check_batt_voltage(void (*lv_handle_func)(void), void (*hv_handle_func)(void), adc_t *adc, int *power_insuffisient_flag, int *previous_power_state) {

//     //data to store adc reading in
//     uint16_t data[1];

    
//     adc_read (*adc, data, sizeof(data));

//     //checks that there is sufficient battery voltage (>= 5V)
//     if (data[0] <= V_CHECK_ADC_THRESHOLD) {
//         *power_insuffisient_flag = 1;
//         printf("LOW POWER %d", *power_insuffisient_flag);
//         dissable_high_power_draw();
//         if (*previous_power_state == 1) {
//             *previous_power_state = 0;
//             dissable_high_power_draw();
//         }    
//     } else {
//         *power_insuffisient_flag = 0;
//         enable_high_power_draw();
//         if (*previous_power_state == 0) {
//             *previous_power_state = 1;
//             pio_output_high(LED_ERROR_PIO);
//             enable_high_power_draw();
//         }
//     }

// }




//----------------------------------------------------------------------------------------------------------------------------------
// LED Tape functions
//----------------------------------------------------------------------------------------------------------------------------------

// static ledbuffer_t *leds_loc;


// void init_racer_led_tape(ledbuffer_t *leds) {
//     // leds = ledbuffer_init (LEDTAPE_PIO, NUM_LEDS);
//     // leds_loc = ledbuffer_init (LEDTAPE_PIO, NUM_LEDS);
//     leds = ledbuffer_init (LEDTAPE_PIO, NUM_LEDS);
// }


void set_led_buffer(ledbuffer_t *leds_l) {
    static int count = 0;
    static bool blue = false;

    

    if (count++ == NUM_LEDS){
        
        // wait for a revolution
        ledbuffer_clear(leds_l);
        if (blue)
        {
            ledbuffer_set(leds_l, 0, 0, 0, 255);
            ledbuffer_set(leds_l, NUM_LEDS / 2, 0, 0, 255);
        }
        else
        {
            ledbuffer_set(leds_l, 0, 255, 0, 0);
            ledbuffer_set(leds_l, NUM_LEDS / 2, 255, 0, 0);
        }
        blue = !blue;
        count = 0;
    }

    // pio_output_high(LED_ERROR_PIO);
    // delay_ms(2500);
    // pio_output_low(LED_ERROR_PIO);
    
    ledbuffer_write (leds_l);
    ledbuffer_advance (leds_l, 1);
    
}




#endif