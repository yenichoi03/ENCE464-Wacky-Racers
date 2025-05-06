/* File:   pwm_test2.c
   Author: M. P. Hayes, UCECE
   Date:   15 April 2013
   Descr:  This example starts two channels simultaneously; one inverted
           with respect to the other.
*/
#include "pwm.h"
#include "pio.h"
#include "delay.h"
#include "panic.h"

int melody[5] = {415.305, 311.127, 207.652, 233.082, 100e3};
 
 // note durations: 4 = quarter note, 8 = eighth note, etc.:
int noteDurations[5] = {4, 4, 4, 1, 4};
 

#define PWM1_PIO PA1_PIO

// If you are using PWM to drive a motor you will need
// to choose a lower frequency!
#define PWM_FREQ_HZ 100e3

static const pwm_cfg_t pwm1_cfg =
{
    .pio = PWM1_PIO,
    .period = PWM_PERIOD_DIVISOR (PWM_FREQ_HZ),
    .duty = PWM_DUTY_DIVISOR (PWM_FREQ_HZ, 50),
    .align = PWM_ALIGN_LEFT,
    .polarity = PWM_POLARITY_HIGH,
    .stop_state = PIO_OUTPUT_LOW
};

int
main (void)
{
    pwm_t pwm1;

    pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_HIGH);

    pwm1 = pwm_init (&pwm1_cfg);
    if (! pwm1)
        panic (LED_ERROR_PIO, 1);

    pwm_channels_start (pwm_channel_mask (pwm1));

    while (1)
    {
        pio_output_toggle (LED_STATUS_PIO);
        delay_ms (2000);
        for (int thisNote = 0; thisNote < 5; thisNote++) {
            // to calculate the note duration, take one second divided by the
            // note type. quarter note = 1000 / 4, eighth note = 1000/8, etc.
            int noteDuration = 1000/noteDurations[thisNote];
            pwm_frequency_set(pwm1, melody[thisNote]);
            delay_ms(noteDuration);
            int pauseBetweenNotes = noteDuration + 50; // delay between pulse
            delay_ms(pauseBetweenNotes);
        }
        pio_output_toggle (LED_STATUS_PIO);
    }

    return 0;
}
