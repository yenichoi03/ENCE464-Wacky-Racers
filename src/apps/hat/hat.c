#include <pio.h>
#include <stdio.h>
#include <math.h>

#include "target.h"
#include "mcu.h"
#include "cpu.h"
#include "sysclock.h"
#include "usb_serial.h"
#include "adxl345.h"

#include "delay.h"
#include "pacer.h"
#include "panic.h"

#define PACER_HZ 20

/*******************************************
 *      Accelerometer Section
 *******************************************/

#define ACCL_UPDATE_HZ 5
#define MAX_ACC 255
#define MAX_DUTY 100

#define X_SCALER 1
#define Y_SCALER 1

typedef struct {
    int left;
    int right;
} Motor;

static twi_cfg_t adxl345_twi_cfg = {
    .channel = TWI_CHANNEL_0,
    .period = TWI_PERIOD_DIVISOR(100000), // 100 kHz
    .slave_addr = 0
};

float clamp(float val, float min, float max)
{
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

Motor accl_calculate_duty_cyles(int acc_x, int acc_y) 
{
    float norm_x = clamp((X_SCALER * (float)acc_x) / MAX_ACC, -1.0f, 1.0f);
    float norm_y = clamp((Y_SCALER * (float)acc_y) / MAX_ACC, -1.0f, 1.0f);

    // Conversion to polar coordinates
    float r = sqrtf((norm_x * norm_x) + (norm_y * norm_y));
    r = clamp(r, 0.0f, 1.0f);
    float theta = atan2f(norm_y, norm_x);
    
    float left = r * sinf(theta) + r * cosf(theta);
    float right = r * sinf(theta) - r * cosf(theta);
    left = clamp(left * MAX_DUTY, -100.0f, 100.0f);
    right = clamp(right * MAX_DUTY, -100.0f, 100.0f);

    Motor result;
    result.left = (int)(left);
    result.right = (int)(right);
    return result;
}

int main(void)
{
    /* Initialise JTAG */
    mcu_jtag_disable();

    /* Initialise USB */
    usb_serial_stdio_init(); // Redirect stdio to USB serial

    /* Initialise LEDs */
    pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_LOW);
    pio_output_set (LED_ERROR_PIO, ! LED_ACTIVE);
    pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_LOW);
    pio_output_set (LED_STATUS_PIO, ! LED_ACTIVE);
    
    /* Initialise accelerometer */
    twi_t adxl345_twi;
    adxl345_t *adxl345;
    
    adxl345_twi = twi_init(&adxl345_twi_cfg); // Initialise the TWI (I2C) bus for the ADXL345
    if (! adxl345_twi)
        panic(LED_ERROR_PIO, 1);

    adxl345 = adxl345_init(adxl345_twi, ADXL345_ADDRESS); // Initialise the ADXL345
    if (! adxl345)
        panic(LED_ERROR_PIO, 2);

    /* Initialise pacer */
    int ticks = 0;
    int count = 0;
    pacer_init(PACER_HZ);

    /* MAIN LOOP*/
    while(1)
    {
        /* Timer */
        pacer_wait(); // Wait until next clock tick.
        ticks++;
        if (ticks < PACER_HZ / ACCL_UPDATE_HZ)
            continue;
        ticks = 0;
        
        /* LED Task*/
        pio_output_toggle(LED_STATUS_PIO);

        /* Accelerometer Task */
        if (! adxl345_is_ready(adxl345)) {
            count++;
            printf ("Waiting for accelerometer to be ready... %d\n", count);
        } else {
            int16_t accel[3];
            if (adxl345_accel_read(adxl345, accel))  {
                Motor duty = accl_calculate_duty_cyles(accel[0], accel[1]);
                printf("x: %4d  y: %4d  z: %4d  |  Duty L: %4d%%  Duty R: %4d%%\n", accel[0], accel[1], accel[2], duty.left, duty.right);
            } else {
                printf("ERROR: failed to read acceleration\n");
            }
        }
    }
}
