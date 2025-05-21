#include <pio.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#include "target.h"
#include "mcu.h"
#include "cpu.h"
#include "sysclock.h"
#include "usb_serial.h"
#include "adxl345.h"
#include "ledbuffer.h"

#include "delay.h"
#include "pacer.h"
#include "panic.h"

#include "adc.h"

#include "nrf24.h"
#include "spi.h"

#include "pwm.h"

/*******************************************
 *      Constants & Structures
 *******************************************/
/* PACER */ 
#define PACER_HZ 20
#define RADIO_SEND_HZ 10
#define RADIO_RECV_HZ 10
#define VOLTAGE_CHECK_HZ 10
#define LED_TAPE_HZ 10

/* VOLTAGE CHECK */ 
#define V_CHECK_ADC_THRESHOLD 2465

/* RADIO */
#define RADIO_ADDRESS 0x0123456889LL
#define RADIO_PAYLOAD_SIZE 32

/* ACCELEROMETER */ 
#define MAX_ACC 255
#define MAX_DUTY 100
#define X_SCALER 1
#define Y_SCALER 1

/* LED TAPE */
#define NUM_LEDS 22

typedef struct {
    int left;
    int right;
} Motor;

/*******************************************
 *      Buzzer Section
 *******************************************/

int melody[5] = {415.305, 311.127, 207.652, 233.082, 100e3};
int noteDurations[5] = {4, 4, 4, 1, 4};

#define PWM_FREQ_HZ 100e3

static const pwm_cfg_t pwm1_cfg =
{
    .pio = BUZZER_PWM_PIO,
    .period = PWM_PERIOD_DIVISOR (PWM_FREQ_HZ),
    .duty = PWM_DUTY_DIVISOR (PWM_FREQ_HZ, 50),
    .align = PWM_ALIGN_LEFT,
    .polarity = PWM_POLARITY_HIGH,
    .stop_state = PIO_OUTPUT_LOW
};

void buzzer_play(pwm_t pwm)
{
    for (int thisNote = 0; thisNote < 5; thisNote++) {
        // to calculate the note duration, take one second divided by the
        // note type. quarter note = 1000 / 4, eighth note = 1000/8, etc.
        int noteDuration = 1000/noteDurations[thisNote];
        pwm_frequency_set(pwm, melody[thisNote]);
        delay_ms(noteDuration);
        int pauseBetweenNotes = noteDuration + 50; // delay between pulse
        delay_ms(pauseBetweenNotes);
    }
}

/*******************************************
 *      Voltage Check Section
 *******************************************/

static const adc_cfg_t adc_cfg =
{
    .bits = 12,
    .channels = BIT(ADC_CHANNEL_1),
    .trigger = ADC_TRIGGER_SW,
    .clock_speed_kHz = 1000
};

/*******************************************
 *      Accelerometer Section
 *******************************************/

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

adxl345_t *adxl345_init (twi_t twi, twi_slave_addr_t addr)
{
    uint8_t response;

    adxl345_t *dev = &_static_adxl345;
    dev->addr = addr;
    dev->twi = twi;

    /* Check the device ID.  */
    response = adxl345_read (dev, ADXL345_DEVID);

    if (response != 0xE5)
        return 0;

    /* Set stream mode.  */
    adxl345_write (dev, ADXL345_FIFO_CTL, 0x80);

    /* Enable measurements.  */
    adxl345_write (dev, ADXL345_POWER_CTL, 0x08);

    /* Set full range with 4 mg/LSB.  */
    adxl345_write (dev, ADXL345_DATA_FORMAT, 0x08);

    return dev;
}

/* I JUST WROTE THESE, MAY NEED TO DOUBLE CHECK BEFORE TESTING! */
void accl_sleep(adxl345_t *dev) {
    adxl345_write (dev, ADXL345_POWER_CTL, 0x04); // Sleep mode
    return dev;
}

void accl__measure(adxl345_t *dev) {
    adxl345_write (dev, ADXL345_POWER_CTL, 0x00); // Standby mode
    adxl345_write (dev, ADXL345_POWER_CTL, 0x03); // Measure mode
    return dev; 
}


/*******************************************
 *      Radio Section
 *******************************************/

int get_radio_channel(void) {
    int radio_channel;
    
    if (pio_input_get(RADIO_CHANNEL_1)) {
        radio_channel = 1;
    } 
    else if (pio_input_get(RADIO_CHANNEL_2)) {
        radio_channel = 2;
    }
    else if (pio_input_get(RADIO_CHANNEL_3)) {
        radio_channel = 3;
    }
    else if (pio_input_get(RADIO_CHANNEL_4)) {
        radio_channel = 4;
    } else {
        radio_channel = 0;
    }
    
    return radio_channel;
}


/*******************************************
 *      LED Tape Section
 *******************************************/

int ledCount = 0;

void enable_LED_tape(ledbuffer_t *leds) {
    
    if (ledCount++ == NUM_LEDS)
    {
        
        // wait for a revolution
        ledbuffer_clear(leds);

        ledbuffer_set(leds, 0, 255, 29, 0); // Orange Red 
        ledbuffer_set(leds, 1, 255, 29, 0); // Orange Red
        ledbuffer_set(leds, 2, 100, 186, 0); // Green
        ledbuffer_set(leds, 3, 100, 186, 0); // Green
        ledbuffer_set(leds, 4, 0, 164, 239); // Blue
        ledbuffer_set(leds, 5, 0, 164, 239); // Blue
        ledbuffer_set(leds, 6, 180, 180, 0); // Yellow
        ledbuffer_set(leds, 7, 180, 180, 0); // Yellow

        ledbuffer_set(leds, 11, 255, 29, 0); // Orange Red
        ledbuffer_set(leds, 12, 255, 29, 0); // Orange Red
        ledbuffer_set(leds, 13, 100, 186, 0); // Green
        ledbuffer_set(leds, 14, 100, 186, 0); // Green
        ledbuffer_set(leds, 15, 0, 164, 239); // Blue
        ledbuffer_set(leds, 16, 0, 164, 239); // Blue
        ledbuffer_set(leds, 17, 180, 180, 0); // Yellow
        ledbuffer_set(leds, 18, 180, 180, 0); // Yellow
    
        ledCount = 0;
    }
    ledbuffer_write (leds);
    // ledbuffer_advance (leds, 2);
}




void initialiseHat(void) {
    /* Initialise JTAG */
    mcu_jtag_disable();

    /* Initialise USB */
    usb_serial_stdio_init(); // Redirect stdio to USB serial

    /* Initialise LEDs */
    pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_LOW);
    pio_output_set (LED_ERROR_PIO, ! LED_ACTIVE);
    pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_LOW);
    pio_output_set (LED_STATUS_PIO, ! LED_ACTIVE);

    /* Initialise Radio Channel Switches */
    pio_config_set (RADIO_CHANNEL_1, PIO_INPUT);
    pio_config_set (RADIO_CHANNEL_2, PIO_INPUT);
    pio_config_set (RADIO_CHANNEL_3, PIO_INPUT);
    pio_config_set (RADIO_CHANNEL_1, PIO_INPUT);
}


int main(void)
{
    initialiseHat();

    /* Initialise buzzer */
    pwm_t pwm1;
    pwm1 = pwm_init (&pwm1_cfg);
    if (! pwm1)
        panic (LED_ERROR_PIO, 1);
    pwm_channels_start (pwm_channel_mask (pwm1));

    /* Initialise radio */
    pio_config_set (RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);
    int radio_channel = get_radio_channel();
    spi_cfg_t spi_cfg =
        {
            .channel = 0,
            .clock_speed_kHz = 1000,
            .cs = RADIO_CS_PIO,
            .mode = SPI_MODE_0,
            .cs_mode = SPI_CS_MODE_FRAME,
            .bits = 8
        };
    nrf24_cfg_t nrf24_cfg =
        {
            .channel = radio_channel,
            .address = RADIO_ADDRESS,
            .payload_size = RADIO_PAYLOAD_SIZE,
            .ce_pio = RADIO_CE_PIO,
            // If the IRQ pin is not connected, use a value of 0.
            // .irq_pio = 0,
            .irq_pio = RADIO_IRQ_PIO,
            .spi = spi_cfg,
        };

    nrf24_t *nrf;
    nrf = nrf24_init (&nrf24_cfg);
    if (! nrf)
        panic (LED_ERROR_PIO, 2);

    /* Initialise voltage check */
    adc_t adc;
    adc = adc_init(&adc_cfg);
    if (! adc)
        panic(LED_ERROR_PIO, 3);
    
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
    int ticksRadioSend = 0;
    int ticksRadioRecv = 0;
    int ticksVoltageCheck = 0;
    int ticksLEDTape = 0;

    int count = 0;
    pacer_init(PACER_HZ);
    
    char bufferRx[RADIO_PAYLOAD_SIZE + 1];
    char bufferTx[RADIO_PAYLOAD_SIZE + 1];

    /* Initialise LED Tape*/
    ledbuffer_t *leds = ledbuffer_init (LEDTAPE_PIO, NUM_LEDS);
    int ledCount = 0;

    /* Initialise power off*/
    bool lowPowerMode = false;

    /* MAIN LOOP*/
    while(1)
    {
        /* Timer */
        pacer_wait(); // Wait until next clock tick.

        /* Accelerometer & Radio Transmit Task */
        ticksRadioSend++;
        if (ticksRadioSend < PACER_HZ / RADIO_SEND_HZ) {
            ticksRadioSend = 0;

            printf ("Radio Channel: %d\n", radio_channel);
            if (! adxl345_is_ready(adxl345)) {
                count++;
                printf ("Waiting for accelerometer to be ready... %d\n", count);
            } else {
                int16_t accel[3];
                
                if (adxl345_accel_read(adxl345, accel))  {
                    Motor duty = accl_calculate_duty_cyles(accel[0], accel[1]);
                    printf("x: %4d  y: %4d |  Duty L: %4d%%  Duty R: %4d%%\n", accel[0], accel[1], duty.left, duty.right);
                    snprintf(bufferTx, sizeof(bufferTx), "%4d %4d\n", duty.left, duty.right);

                } else {
                    printf("ERROR: failed to read acceleration and transmit to radio\n");
                }
            }
            nrf24_write(nrf, bufferTx, RADIO_PAYLOAD_SIZE);
        }

        
        /* Radio Task Reciever & Buzzer Task*/
        ticksRadioRecv++;
        if (ticksRadioRecv < PACER_HZ / RADIO_RECV_HZ) {
            ticksRadioRecv = 0;

            uint8_t bytes;

            bytes = nrf24_read (nrf, bufferRx, RADIO_PAYLOAD_SIZE);
            if (bytes != 0)
            {
                bufferRx[bytes] = 0;
                printf ("Recieved: %s\n", bufferRx);
                pio_output_toggle (LED_STATUS_PIO);
                if (strcmp((char*) bufferRx, "T\r\n") == 0)
                {
                    printf("Response: Bumper Hit!\n");
                    buzzer_play(pwm1);
                }
            }
        }

        /* Voltage Check Task */
        ticksVoltageCheck++;
        if (ticksVoltageCheck < PACER_HZ / VOLTAGE_CHECK_HZ) {
            ticksVoltageCheck = 0;
            uint16_t data[1];
            adc_read(adc, data, sizeof (data));
            if (data[0] < V_CHECK_ADC_THRESHOLD){
                pio_output_high(LED_STATUS_PIO);
                pio_output_toggle (LED_ERROR_PIO);
                lowPowerMode = true;
            } else {
                pio_output_toggle(LED_STATUS_PIO);
                pio_output_high (LED_ERROR_PIO);
                lowPowerMode = false;
            }
        }

        /* LED Task*/

        ticksLEDTape++;
        if (ticksLEDTape < PACER_HZ / LED_TAPE_HZ) {
            ticksLEDTape = 0;

            if (lowPowerMode){
                ledbuffer_clear(leds);
                ledbuffer_write(leds);
            } else {
                enable_LED_tape(leds);
            }

        }
  

    }
}
