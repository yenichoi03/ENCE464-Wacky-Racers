#include <pio.h>
#include "target.h"
#include "mcu.h"
#include "cpu.h"
#include "sysclock.h"
#include "usb_serial.h"
#include <math.h>


/* Define LED flash rate in Hz.  */
#define LED_FLASH_RATE 2

static void heartbeat (void)
{
    static uint ticks = 0;

    ticks++;

    if (ticks >= SYSCLOCK_HZ / LED_FLASH_RATE / 2)
    {
        ticks = 0;

        /* Toggle LED.  */
        pio_output_toggle (LED_STATUS_PIO);
    }
}

void cartesian_to_polar (int x, int y){
    int r = sqrt(x*x + y*y);
    float theta = atan(y/x) * 57.296;
    printf("%f\n", theta);
}

int
main (void)
{
    uint ticks = 0;
    mcu_jtag_disable ();
    usb_serial_stdio_init ();
    
    /* Configure STATUS LED PIO as output and set high.  The LED should
       turn on if wired active-high.  */
    pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_HIGH);

    sysclock_init ();
    /* Register heartbeat function to be periodically called every
       sysclock tick.  */
    sysclock_callback (heartbeat);
    

    while (1)
    {
        /* This turns off CPU clock while waiting for an interrupt, in
           this case the sysclock interrupt.  This saves power.  */
           cartesian_to_polar(3, 4);
           cpu_wfi ();
    }
}
