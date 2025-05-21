/* File:   motor.c
   Author: M. P. Hayes, UCECE
   Date:   15 April 2013
   Descr:  This example starts two channels simultaneously; one inverted
           with respect to the other.
*/
#include "pwm.h"
#include "pio.h"
#include "delay.h"
#include "panic.h"


// If you are using PWM to drive a motor you will need
// to choose a lower frequency!
#define PWM_FREQ_HZ 500


typedef enum Motor_decay_mode {
    SLOW,
    FAST
} Decay_mode;

typedef enum H_bridge {
    ENABLE,
    DISSABLE
} H_bridge_enable;


static pwm_t left_pwm1;
static pwm_t left_pwm2;

static pwm_t right_pwm1;
static pwm_t right_pwm2;

static Decay_mode left_motor_decay = SLOW;
static Decay_mode right_motor_decay = SLOW;

//left PWM Channels
static const pwm_cfg_t left_pwm1_cfg =
{
    .pio = MOTOR_LEFT1_PWM_PIO,
    .period = PWM_PERIOD_DIVISOR (PWM_FREQ_HZ),
    .duty = PWM_DUTY_DIVISOR (PWM_FREQ_HZ, 50), //50
    .align = PWM_ALIGN_LEFT,
    .polarity = PWM_POLARITY_HIGH,
    .stop_state = PIO_OUTPUT_LOW
};

static const pwm_cfg_t left_pwm2_cfg =
{
    .pio = MOTOR_LEFT2_PWM_PIO,
    .period = PWM_PERIOD_DIVISOR (PWM_FREQ_HZ),
    .duty = PWM_DUTY_DIVISOR (PWM_FREQ_HZ, 0),
    .align = PWM_ALIGN_LEFT,
    .polarity = PWM_POLARITY_HIGH,
    .stop_state = PIO_OUTPUT_LOW
};


//Right PWM Channels
static const pwm_cfg_t right_pwm1_cfg =
{
    .pio = MOTOR_RIGHT1_PWM_PIO,
    .period = PWM_PERIOD_DIVISOR (PWM_FREQ_HZ),
    .duty = PWM_DUTY_DIVISOR (PWM_FREQ_HZ, 0), //50
    .align = PWM_ALIGN_LEFT,
    .polarity = PWM_POLARITY_HIGH,
    .stop_state = PIO_OUTPUT_LOW
};

static const pwm_cfg_t right_pwm2_cfg =
{
    .pio = MOTOR_RIGHT2_PWM_PIO,
    .period = PWM_PERIOD_DIVISOR (PWM_FREQ_HZ),
    .duty = PWM_DUTY_DIVISOR (PWM_FREQ_HZ, 0),
    .align = PWM_ALIGN_LEFT,
    .polarity = PWM_POLARITY_HIGH,
    .stop_state = PIO_OUTPUT_LOW
};




void init_motors(void)
{
    left_pwm1 = pwm_init (&left_pwm1_cfg);
    if (! left_pwm1)
        panic (LED_ERROR_PIO, 1);

    left_pwm2 = pwm_init (&left_pwm2_cfg);
    if (! left_pwm2)
        panic (LED_ERROR_PIO, 2);

    right_pwm1 = pwm_init (&right_pwm1_cfg);
    if (! right_pwm1)
        panic (LED_ERROR_PIO, 1);

    right_pwm2 = pwm_init (&right_pwm2_cfg);
    if (! right_pwm2)
        panic (LED_ERROR_PIO, 2);

    pwm_channels_start (pwm_channel_mask (right_pwm1) | pwm_channel_mask (right_pwm2) | pwm_channel_mask (left_pwm1) | pwm_channel_mask (left_pwm2));

}

void set_H_bridge_enable(H_bridge_enable H_bridge_set_enable)
{
    switch (H_bridge_set_enable) {
        case ENABLE:
            pio_config_set (H_BRIDGE_ENABLE, PIO_OUTPUT_HIGH);
            break;
        case DISSABLE:
            pio_config_set (H_BRIDGE_ENABLE, PIO_OUTPUT_HIGH);
            break;
    }
    
}

void left_motor_control (int speed) 
{
    int other = 0;

    switch (left_motor_decay) {
        case SLOW:
            other = 0;
            break;
        case FAST:
        other = 1000;
            break;
            
    }
    if (speed >= 0) {
        pwm_duty_ppt_set (left_pwm1, speed);
        pwm_duty_ppt_set (left_pwm2, other);
    } else  {
        pwm_duty_ppt_set (left_pwm1, other);
        pwm_duty_ppt_set (left_pwm2, (-1 * speed));
    }
    
    
}

void right_motor_control (int speed)
{
    int other = 0;

    switch (right_motor_decay) {
        case SLOW:
            other = 0;
            break;
        case FAST:
        other = 1000;
            break;
            
    }
    if (speed >= 0) {
        pwm_duty_ppt_set (right_pwm1, speed);
        pwm_duty_ppt_set (right_pwm2, other);
    } else  {
        pwm_duty_ppt_set (right_pwm1, other);
        pwm_duty_ppt_set (right_pwm2, (-1 * speed));
    }
}