
#include "target.h"
#include "motor.h"
#include "pwm.h"
#include "mcu.h"

#include <stdio.h>
#include <string.h>
#include "usb_serial.h"

#include "pio.h"
#include "delay.h"
#include "panic.h"

#include "motor.h"



//void init_board():
    
#define DELAY_MS 10


void initialise_racer(void)
{
    //disable JTAG Pins
    mcu_jtag_disable();

    //initialise the motors
    init_motors();
}


int
main (void)
{
    // TODO: write racer program here...
    int type = 1;


    initialise_racer();

    // Redirect stdio to USB serial
    if (usb_serial_stdio_init () < 0) {
        panic(LED_ERROR_PIO, 3);
    }

    
    pio_config_set (BUMPER_PIO, PIO_INPUT);
    pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_HIGH);
    pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_HIGH);

    if (type == 1) {
        pio_config_set(LED_INFO_PIO, PIO_OUTPUT_HIGH);
    } else {
        pio_config_set(LED_INFO_PIO, PIO_OUTPUT_LOW);
    }
    set_H_bridge_enable(ENABLE);
    

    while (1)
    {
        char buf[256];
        if (fgets(buf, sizeof(buf), stdin)) {
            int op1; 
            int op2;
            // sscanf returns the number of input items successfully matched
            if (sscanf(buf, "%d %d",&op1, &op2) == 2) {
                // if (op1 > 1000) {
                //     op1 = 1000;
                // } 
                // if (op1 < -1000) {
                //     op1 = -1000;
                // } 
                // if (op2 > 1000) {
                //     op2 = 1000;
                // } 
                // if (op2 < -1000) {
                //     op2 = -1000;
                // } 
                left_motor_control(op1);
                right_motor_control(op2);
                printf("L %d, R %d\n", op1, op2);
                pio_output_toggle (LED_INFO_PIO); 


            } else {
                printf("Invalid input\n");
                pio_output_toggle (LED_ERROR_PIO);

            }
        }
        // left_motor_control(800);
        delay_ms(100);
        // pio_output_toggle (LED_INFO_PIO);
        // pio_output_toggle (LED_STATUS_PIO);
        // delay_ms(500);
        // pio_output_toggle (LED_INFO_PIO);
        // pio_output_toggle (LED_STATUS_PIO);
        // left_motor_control(-800);
        // delay_ms(500);
        // pio_output_toggle (LED_INFO_PIO);
        // pio_output_toggle (LED_STATUS_PIO);
        // delay_ms(500);
        // pio_output_toggle (LED_INFO_PIO);
        // pio_output_toggle (LED_STATUS_PIO);
        if (pio_input_get(BUMPER_PIO) == 0) {

            pio_output_high (LED_ERROR_PIO);
            

        } else {
            pio_output_low(LED_ERROR_PIO);
        }

    }

    return 0;


}