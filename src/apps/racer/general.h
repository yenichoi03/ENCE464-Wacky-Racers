#ifndef GENERAL_H
#define GENERAL_H

#include <pio.h>
#include "sysclock.h"
#include "adc.h"
#include "ledbuffer.h"




//-----------------------------------------------------
//systick handeling functions
void initialise_sysclock_handeling(void);


//-----------------------------------------------------
//ADC handeling functions

void initialise_adc(adc_cfg_t *adc_cfg, adc_t *adc);
// void check_batt_voltage(void (*lv_handle_func)(void), void (*hv_handle_func)(void), adc_t *adc, int *power_insuffisient_flag, int *previous_power_state);

//-----------------------------------------------------
//LED Tape handeling functions
void init_racer_led_tape(ledbuffer_t *leds);
void set_led_buffer(ledbuffer_t *leds);

#endif



