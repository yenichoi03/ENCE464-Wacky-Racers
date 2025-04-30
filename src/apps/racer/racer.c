
#include "target.h"
#include "motor.h"
#include "pwm.h"
#include "mcu.h"

#include "pio.h"
#include "delay.h"
#include "panic.h"

#include "motor.h"



//void init_board():
    


void initialise_racer()
{
    //disable JTAG Pins
    mcu_jtag_disable();

    //initialise the motors
    init_motors();
    // init_left_motor();
    // init_right_motor();
}


int
main (void)
{
    // TODO: write racer program here...
    int type = 2;

    initialise_racer();

    

    pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_HIGH);
    if (type == 1) {
        pio_config_set(LED_INFO_PIO, PIO_OUTPUT_HIGH);
    } else {
        pio_config_set(LED_INFO_PIO, PIO_OUTPUT_LOW);
    }
    set_H_bridge_enable(ENABLE);
    

    while (1)
    {
        left_motor_control(800);
        delay_ms(500);
        pio_output_toggle (LED_INFO_PIO);
        pio_output_toggle (LED_STATUS_PIO);
        delay_ms(500);
        pio_output_toggle (LED_INFO_PIO);
        pio_output_toggle (LED_STATUS_PIO);
        left_motor_control(-800);
        delay_ms(500);
        pio_output_toggle (LED_INFO_PIO);
        pio_output_toggle (LED_STATUS_PIO);
        delay_ms(500);
        pio_output_toggle (LED_INFO_PIO);
        pio_output_toggle (LED_STATUS_PIO);
    }

    return 0;


}