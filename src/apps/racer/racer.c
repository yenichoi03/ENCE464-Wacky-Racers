#include <stdlib.h>
#include <stdbool.h> 
#include "target.h"
#include "motor.h"
#include "pwm.h"
#include "mcu.h"
#include "cpu.h"
#include "pacer.h"
#include "nrf24.h"
#include "spi.h"
#include "adc.h"
#include "ledbuffer.h"


#include <stdio.h>
#include <string.h>
#include "usb_serial.h"

#include "pio.h"
#include "delay.h"
#include "panic.h"


// user defined
#include "motor.h"
#include "general.h"
#include "radio.h"
#include "racer_io.h"





#define LED_FLASH_RATE 2



//define pacer rates
#define PACER_RATE 400

// sleep period for bumper hit
#define SLEEP_PERIOD 10
#define SLEEP_WAIT_PERIOD 1


//void init_board():
    
#define DELAY_MS 10

// optional radio channel
#define NRF24_RADIO_CHANNEL_0 90
#define NRF24_RADIO_CHANNEL_1 5
#define NRF24_RADIO_CHANNEL_2 18
#define NRF24_RADIO_CHANNEL_3 49
#define NRF24_RADIO_CHANNEL_4 70
//delete later
// #define RADIO_ADDRESS 0x0123456889LL//0x0123456789LL//0x0123456889LL


// remove later
// #define RADIO_CHANNEL 1
#define RADIO_ADDRESS 0x0149726682LL
// #define RADIO_CHANNEL 4
// #define RADIO_ADDRESS 0x0123456789LL
#define IDENTIFIER_KEY 2864 // if first int measured is not this ignore message

// #define RADIO_CHANNEL 5
// #define RADIO_ADDRESS 0x0123456789LL
#define RADIO_PAYLOAD_SIZE 32



#define V_CHECK_ADC_THRESHOLD 2500 //#define V_CHECK_ADC_THRESHOLD 2465


//radio channels

// typedef enum radio_channels {
//     set_radio_channel_1 = RADIO_CHANNEL_1,
//     set_radio_channel_2 = RADIO_CHANNEL_2,
//     set_radio_channel_3 = RADIO_CHANNEL_3,
//     set_radio_channel_4 = RADIO_CHANNEL_4
// } radio_channel;



// power flags
static int power_insuffisient_flag = 0;
static int previous_power_state = 1;

// bumper sensor flag
static int bumper_flag = 0;
static int bumper_wait_flag = 0;
static bool sent_bumper_hit = false;

// radio transmit ready flag
static int radio_message_tx_avaliable = 0;

//old radio channel flag
// static uint8_t current_channel = RADIO_CHANNEL_0;
static uint8_t radio_channel_sel = 4;

// sleep flag
static bool sleep_flag = 0;
static bool sleep_button_press_flag = 0;
static bool sleep_button_relesed = 1;
static bool LED_tape_enable = 1;
static bool radio_listning = 0;
static bool request_bumper_state = 0;


static int left_motor_speed = 0;
static int right_motor_speed = 0;



//globals -could put into funktions but i am lazy
//adc container
adc_cfg_t adc_cfg;
adc_t adc;

//radio container
nrf24_t *nrf;

//led tape container
ledbuffer_t *led_tape;




//----------------------------------------------------------------------------------------------------------------------------------
// Helper Functions
//----------------------------------------------------------------------------------------------------------------------------------

void dissable_high_power_draw(void){
    
    //when below 5V (2500 on adc)

    //dissable H-Bridge
    pio_config_set (H_BRIDGE_ENABLE, PIO_OUTPUT_LOW);

    // dissable the radio
    pio_config_set(RADIO_CE_PIO, PIO_OUTPUT_LOW);

    //dissable the radio power
    pio_config_set (RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_LOW);

    clear_led_buff(led_tape);
    delay_ms(10);
    clear_led_buff(led_tape);

    set_all_LED(0);

    //power down radio
    nrf24_power_down (nrf);
    radio_listning = 0;


    // disable the dasterdly
    //pio_config_set(LED_INFO_PIO, PIO_OUTPUT_HIGH);
}

void enable_high_power_draw(void){
    
    //when below 5V (2500 on adc)

    //dissable H-Bridge
    pio_config_set (H_BRIDGE_ENABLE, PIO_OUTPUT_HIGH);

    // dissable the radio
    pio_config_set(RADIO_CE_PIO, PIO_OUTPUT_HIGH);

    //dissable the radio power
    pio_config_set (RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);
    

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
            .channel = radio_channel_sel,
            .address = RADIO_ADDRESS,
            .payload_size = RADIO_PAYLOAD_SIZE,
            .ce_pio = RADIO_CE_PIO,
            .irq_pio = RADIO_IRQ_PIO,
            .spi = spi_cfg,
        };



    pio_config_set(RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);
    delay_ms(10);

    nrf = nrf24_init (&nrf24_cfg);
        if (! nrf) {

        pio_config_set(RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);
        delay_ms(10);

        nrf = nrf24_init (&nrf24_cfg);
    }


}
void sleep_mode_enable(void) {

    //dissable all high power devices
    dissable_high_power_draw();
    pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_LOW);

    //set all the leds to be off
    set_all_LED(0);

    // clear the LED buffer
    clear_led_buff(led_tape);
    delay_ms(10);
    set_all_LED(0);

    clear_led_buff(led_tape);


}

void sleep_mode_disable(void) {

    //enable all high power devices
    enable_high_power_draw();
    //pio_config_set (LED_INFO_PIO, PIO_OUTPUT_LOW);

    set_all_LED(0);

    
    
}



//----------------------------------------------------------------------------------------------------------------------------------
// Scheduler
//----------------------------------------------------------------------------------------------------------------------------------

//---------------------------------------------------
//define frequencies to carry out procceses

//core frequencies
#define SLEEP_REQ_CHECK_FREQ 4

//LED freq
#define LED_FREQ 5

//Radio frequencies
#define RADIO_RECEVE_FREQ 250
#define RADIO_TRANSMIT_FREQ 30
#define RADIO_CHANNEL_CHECK_FREQ 2

//peripheral frequencies
#define MOTOR_SET_FREQ 70
#define BUMPER_CHECK_FREQ 10  
#define BATT_VOLTAGE_CHECK_FREQ 10
#define LED_TAPE_UPDATE_FREQ 10//30
#define MOTOR_SPEED_UPDATE_FREQ 5




// static void heartbeat (void);


void initialise_sysclock_handeling(void) {
    // initialises the sysclock
    sysclock_init ();
    /* Register heartbeat function to be periodically called every
        sysclock tick.  */
    // sysclock_callback (heartbeat);
}




/* This is periodically called from an interrupt service routine so
   care is required if use shared variables.  */
static void heartbeat (void)
{

    // static uint ticksa = 0;

    // ticksa++;

    // if (ticksa >= SYSCLOCK_HZ / LED_FLASH_RATE / 2)
    // {
    //     ticksa = 0;

    //     /* Toggle LED.  */
    //     pio_output_toggle (LED_STATUS_PIO);
    // }





    static uint sleep_mode_ticks = 0;
    static uint test_tick = 0;

    // static char rx_buffer[RADIO_PAYLOAD_SIZE + 1];
    // static char tx_buffer[RADIO_PAYLOAD_SIZE + 1];

    // update tick counter
    if (sleep_flag) {
        sleep_mode_ticks++;

        if (sleep_mode_ticks >= SYSCLOCK_HZ / SLEEP_REQ_CHECK_FREQ) {

            // check wether sleep mode has been enabled
            // sleep_flag = 0;
            if (sleep_flag) {
                sleep_button_check(&sleep_flag, &sleep_button_press_flag, &sleep_button_relesed, sleep_mode_enable, sleep_mode_disable);
            }
            

            //re-set sleep mode ticks
            sleep_mode_ticks = 0;
        }

        // test_tick++;

        // if (test_tick >= SYSCLOCK_HZ / LED_FLASH_RATE / 2)
        // {
        //     test_tick = 0;

        //     /* Toggle LED.  */
        //     pio_output_toggle (LED_INFO_PIO);
        // }
    }
        
                
}
   
   
   







void initialise_racer(adc_cfg_t *adc_cfg, adc_t *adc)
{

    //initialise the system clock
    initialise_sysclock_handeling();

    //disable JTAG Pins
    mcu_jtag_disable();
    
    //initialise the motors
    init_motors();

    //initialise the ADC
    initialise_adc(adc_cfg, adc);

    if (! adc) {
        panic (LED_ERROR_PIO, 1);
    }
        

    //initialise the USB 
    // if ( < 0) {
    //     panic(LED_ERROR_PIO, 3);
    // }

    usb_serial_stdio_init();

    //initialise bumper
    bumper_init();

    // Init LED pins
    pio_config_set (LED_STATUS_PIO, PIO_OUTPUT_HIGH);
    pio_config_set (LED_INFO_PIO, PIO_OUTPUT_HIGH);
    pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_HIGH);
    
    pio_config_set (MFET_PIO, PIO_OUTPUT_LOW);

    pio_config_set(PB1_PIO, PIO_PULLUP);

    set_H_bridge_enable(ENABLE);
    pio_config_set (RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);

    //set radio channel select switches to input
    pio_config_set (RADIO_CHANNEL_SWITCH_1, PIO_PULLUP);
    pio_config_set (RADIO_CHANNEL_SWITCH_2, PIO_PULLUP);

    // Configure sleep button PIO as input with pullup. 
    pio_config_set (BUTTON_PIO, PIO_PULLUP);

    //initialise the LED Tape Buffer
    led_tape = ledbuffer_init (LEDTAPE_PIO, 22);

    //initialise the interupt handler
    sysclock_callback (heartbeat);


}








void get_radio_channel(uint8_t *nrf24_radio_channel) {
    // int radio_channel;
    uint8_t test_radio_channel = 0;
    
    if (pio_input_get(RADIO_CHANNEL_1)) {
        //test_radio_channel = 1;
        test_radio_channel = test_radio_channel + 2;
        // *nrf24_radio_channel = 5;
    } 
    
    if (pio_input_get(RADIO_CHANNEL_2)) {
        // test_radio_channel = 2;
        test_radio_channel = test_radio_channel + 1;
        // *nrf24_radio_channel = 3;
    }

    if (test_radio_channel == 0) {
        test_radio_channel = NRF24_RADIO_CHANNEL_1;
    } else if (test_radio_channel == 1) {
        test_radio_channel = NRF24_RADIO_CHANNEL_2;
    } else if (test_radio_channel == 2) {
        test_radio_channel = NRF24_RADIO_CHANNEL_3;
    } else if (test_radio_channel == 3) {
        test_radio_channel = NRF24_RADIO_CHANNEL_4;
    } else {
        test_radio_channel = NRF24_RADIO_CHANNEL_0;
    }
    //
    
    *nrf24_radio_channel = test_radio_channel;
    
}






//--------------------------------------------------------------------------------do later-------------------------------------
// int get_radio_channel(void) {
//     pio_config_set(RADIO_CE_PIO, PIO_OUTPUT_HIGH);
//     return 1;
// }




int
main (void)
{
    //adc container
    // adc_cfg_t adc_cfg;
    // adc_t adc;

    //radio container
    // nrf24_t *nrf;

    // spi_cfg_t spi_cfg =
    // {
    //     .channel = 0,
    //     .clock_speed_kHz = 1000,
    //     .cs = RADIO_CS_PIO,
    //     .mode = SPI_MODE_0,
    //     .cs_mode = SPI_CS_MODE_FRAME,
    //     .bits = 8
    // };
    // nrf24_cfg_t nrf24_cfg =
    // {
    //     .channel = RADIO_CHANNEL,
    //     .address = RADIO_ADDRESS,
    //     .payload_size = RADIO_PAYLOAD_SIZE,
    //     .ce_pio = RADIO_CE_PIO,
    //     // If the IRQ pin is not connected, use a value of 0.
    //     // .irq_pio = 0,
    //     .irq_pio = RADIO_IRQ_PIO,
    //     .spi = spi_cfg,
    // };

    //----------------------------------------------------------------------------------------
    // initialize radio
    //----------------------------------------------------------------------------------------
    initialise_racer(&adc_cfg, &adc); 

    pio_config_set (RADIO_CHANNEL_1, PIO_INPUT);
    pio_config_set (RADIO_CHANNEL_2, PIO_INPUT);
    pio_config_set (RADIO_CHANNEL_3, PIO_INPUT);
    pio_config_set (RADIO_CHANNEL_4, PIO_INPUT);

    delay_ms(10);
    get_radio_channel(&radio_channel_sel);
    // radio_channel_sel = 6;
    // radio_channel_sel = get_radio_channel(&radio_channel_sel);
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
            .channel = radio_channel_sel,
            .address = RADIO_ADDRESS,
            .payload_size = RADIO_PAYLOAD_SIZE,
            .ce_pio = RADIO_CE_PIO,
            .irq_pio = RADIO_IRQ_PIO,
            .spi = spi_cfg,
        };



    pio_config_set(RADIO_POWER_ENABLE_PIO, PIO_OUTPUT_HIGH);
    delay_ms(10);

    nrf = nrf24_init (&nrf24_cfg);
    if (! nrf) {
        panic (LED_ERROR_PIO, 2);
    }
    // nrf = nrf24_init (&nrf24_cfg);
    // if (! nrf) {
    // panic (LED_ERROR_PIO, 2);
    // }

    // int* res;


    static uint ticks = 0;
    static uint bumper_ticks = 0;
    static uint sleep_ticks = 0;
    static uint LED_flash_ticks = 0;
    static uint LED_signal_ticks = 0;
    static uint LED_tape_ticks = 0;
    static uint batt_tick = 0;
    static uint bumper_pause_count = 0;
    static uint bumper_wait_count = 0;

    static uint power_sleep_count = 0;
    static uint radio_tx_ticks = 0;
    static uint radio_rx_ticks = 0;
    static uint motor_update_ticks = 0;

    static uint MFET_ticks = 0;
    static uint MFET_FLAG = 0;
    static int MFET_period = 5; 
    

    static uint transmit_count = 0;
    // pacer_init(PACER_RATE);

    while (1)
    {   
        // printf("%d", radio_channel_sel);
        cpu_wfi ();
        if (!sleep_flag) {
            // update tick counter
            ticks++;
            sleep_ticks++;
            

            if (sleep_ticks >= SYSCLOCK_HZ / SLEEP_REQ_CHECK_FREQ) {

                // check wether sleep mode has been enabled
                sleep_button_check(&sleep_flag, &sleep_button_press_flag, &sleep_button_relesed, sleep_mode_enable, sleep_mode_disable);

                //re-set sleep mode ticks
                sleep_ticks = 0;
            }

            //----------------------------------------------------------------------------------------
            // flash normal LED
            //----------------------------------------------------------------------------------------
            if ((!power_insuffisient_flag) && (!bumper_flag)) {

                LED_flash_ticks++;

                if (LED_flash_ticks >= PACER_RATE / LED_FLASH_RATE)
                {

                    LED_flash_ticks = 0;

                    /* Toggle LED.  */
                    pio_output_toggle (LED_STATUS_PIO);
                }
            } else if (power_insuffisient_flag) {
                pio_output_high(LED_STATUS_PIO);
            }

            //----------------------------------------------------------------------------------------
            // check voltage level
            //----------------------------------------------------------------------------------------
            batt_tick++;

            if (batt_tick >= SYSCLOCK_HZ/ BATT_VOLTAGE_CHECK_FREQ) {

                batt_tick = 0;
                // checks there is sufficient battery voltage
                check_batt_voltage(dissable_high_power_draw, enable_high_power_draw, &adc, &power_insuffisient_flag, &previous_power_state); 
            }


            //----------------------------------------------------------------------------------------
            // check for bumper collision
            //----------------------------------------------------------------------------------------
            bumper_ticks++;

            if (bumper_ticks >= SYSCLOCK_HZ/ BUMPER_CHECK_FREQ) {
                bumper_ticks = 0;
                if (!bumper_wait_flag){
                    check_bumper_collision(&bumper_flag);//, tx_buffer, sizeof(tx_buffer));

                }
            }


            //----------------------------------------------------------------------------------------
            //increment paused period for bumper contact
            //----------------------------------------------------------------------------------------
            if (bumper_flag) {
                bumper_pause_count++;
                if (bumper_pause_count >= (SLEEP_PERIOD * SYSCLOCK_HZ)) {
                    bumper_pause_count = 0;
                    bumper_flag = 0;
                    set_all_LED(0);
                    bumper_wait_flag = 1;
                    pio_output_low(LED_INFO_PIO);

                }
                bumper_pause_count++;
            }

            if (bumper_wait_flag) {
                bumper_wait_count++;
                if (bumper_wait_count >= (SLEEP_WAIT_PERIOD * SYSCLOCK_HZ)) {
                    bumper_wait_count = 0;
                    bumper_wait_flag = 0;
                    pio_output_high(LED_INFO_PIO);


                }
            }

            //----------------------------------------------------------------------------------------
            // flash signal LEDS
            //----------------------------------------------------------------------------------------
            LED_signal_ticks++;

            if (LED_signal_ticks >= SYSCLOCK_HZ / LED_FREQ) {
                //reset flag
                LED_signal_ticks = 0;
                LED_display_status(power_insuffisient_flag, bumper_flag);
            }
                
            


            //----------------------------------------------------------------------------------------
            // Send and recive radio
            //----------------------------------------------------------------------------------------
            // radio_rx_ticks++;

            // if (radio_tx_ticks >= SYSCLOCK_HZ / RADIO_TRANSMIT_FREQ) {

            //     radio_tx_ticks = 0;

            //     char tx_buffer[RADIO_PAYLOAD_SIZE + 1];

            //     // check_bumper_collision(&bumper_flag, tx_buffer, sizeof(tx_buffer));
            //     if (bumper_flag) {
            //         //pio_output_high (LED_ERROR_PIO);
            //         //*bumper_flag = 1;
            //         snprintf (tx_buffer, sizeof(tx_buffer), "T\r\n");
            //     } else {
            //         // pio_output_low(LED_ERROR_PIO);
            //         // *bumper_flag = 0;
            //         snprintf (tx_buffer, sizeof(tx_buffer), "F\r\n");
            //     }

            //     // snprintf (tx_buffer, sizeof(tx_buffer), "T\r\n");

            //     if (!nrf24_write (nrf, tx_buffer, RADIO_PAYLOAD_SIZE)) {
            //         // pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_LOW);
            //         // delay_ms(20); 
            //         // pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_HIGH);
            //     }
            // }



            MFET_ticks++;
            if (MFET_ticks >= (SYSCLOCK_HZ * MFET_period) / 2 ) {

                if (!power_insuffisient_flag) {
                    if (MFET_FLAG == 1) {
                        MFET_FLAG = 0;
                        pio_config_set (MFET_PIO, PIO_OUTPUT_LOW);
                    } else {
                        MFET_FLAG = 1;
                        pio_config_set (MFET_PIO, PIO_OUTPUT_HIGH);
                    }
                } else {

                }
                MFET_ticks = 0;

                MFET_ticks = 0;
            }




            //----------------------------------------------------------------------------------------------------------------------
            //----------------------------------------------------------------------------------------------------------------------
            // Functions that require sufficient power
            //----------------------------------------------------------------------------------------------------------------------
            //----------------------------------------------------------------------------------------------------------------------
            if (!power_insuffisient_flag) {


                
                
            
                //----------------------------------------------------------------------------------------
                // Cycle LED Tape
                //----------------------------------------------------------------------------------------
                LED_tape_ticks++;
                if (LED_tape_ticks >= (SYSCLOCK_HZ / LED_TAPE_UPDATE_FREQ) / 2 ) {
                    if (!power_insuffisient_flag) {
                        LED_tape_ticks = 0;

                        if (!bumper_flag) {
                            set_led_buffer_normal(led_tape);
                        } else {
                            set_led_buffer_warning(led_tape);
                        } 
                    } else {
                        clear_led_buff(led_tape);
                    }
                    
                    
                }


                //----------------------------------------------------------------------------------------------------------------------
                // Radio stuff
                //----------------------------------------------------------------------------------------------------------------------


                //----------------------------------------------------------------------------------------
                // Radio recive
                //----------------------------------------------------------------------------------------
                radio_rx_ticks++;

                if ((radio_rx_ticks >= (SYSCLOCK_HZ / RADIO_RECEVE_FREQ)) && (!request_bumper_state)) {
                    // printf ("test");
                    pio_output_toggle (LED_INFO_PIO);
                    // delay_ms(10);

                    radio_rx_ticks = 0;

                    char buffer[RADIO_PAYLOAD_SIZE];

                    if (request_bumper_state == 0) {
                        if (radio_listning) {
                            // printf("try read\n");
                            // delay_ms(20);
                            uint8_t rx_Bytes;

                            rx_Bytes = nrf24_read (nrf, buffer, sizeof (buffer));

                            if (rx_Bytes != 0)
                            {
                                int result_int[] = {0, 0, 0, 0, 0};

                                // pio_output_set (LED_INFO_PIO, 0);
                                printf ("RX: %s\n", buffer);
                                // delay_ms(50);
                                // buffer[rx_bytes] = 0;

                                StringToInt(buffer, result_int, 5);
                                if (result_int[0] == IDENTIFIER_KEY) {
                                    left_motor_speed = ((result_int[1] * 20) / 3);
                                    right_motor_speed = ((result_int[2] * 20) / 3);
                                    if (result_int[3] == 1) {
                                        request_bumper_state = 1;
                                    } else {
                                        request_bumper_state = 0;
                                    }
                                     
                                }
                                

                                pio_output_set (LED_INFO_PIO, 0);

                                // if (res[2] == 1) { // request bumper state => 'f' (res[2] = 1 )
                                //     request_bumper_state = 1;
                                // } 
                                
                            }
                            else
                            {
                                pio_output_set (LED_INFO_PIO, 1);
                            }
                        }

                        else
                        {
                            if (!nrf24_listen (nrf)) {
                                // panic (LED_ERROR_PIO, 6);
                            }
                            pio_output_set (LED_INFO_PIO, 1);
                            radio_listning = 1;
                        }
                    }

                    

                    // uint8_t rx_bytes;  

        //         int* res;

        //         rx_bytes = nrf24_read (nrf, rx_buffer, RADIO_PAYLOAD_SIZE);

        //         if (rx_bytes != 0)
        //         {
        //             rx_buffer[rx_bytes] = 0;
        //             printf ("%s\n", rx_buffer);
        //             res = StringToInt(rx_buffer, 2);
        //             printf("= %d %d\n", res[0], res[1]);
        //             pio_output_toggle (LED_INFO_PIO);
        //             left_motor_control(res[0] * 10);
        //             right_motor_control(res[1] * 10);
        //         }
                }


                //----------------------------------------------------------------------------------------
                // Radio Transmit
                //----------------------------------------------------------------------------------------
                radio_tx_ticks++;

                if (radio_tx_ticks >= (SYSCLOCK_HZ /RADIO_TRANSMIT_FREQ)) {

                    char tx_buffer[RADIO_PAYLOAD_SIZE];

                    // if (transmit_count < 3) {
                    //     transmit_count++; 


                        if (bumper_flag && !sent_bumper_hit){    
                            sent_bumper_hit = true;
                            if (radio_listning)
                            {
                                nrf24_power_down (nrf);
                                radio_listning = 0;
                            }

                            if (bumper_flag) {
                                sprintf (tx_buffer, "T\n\r");
                            } else {
                                sprintf (tx_buffer, "F\n\r");
                            }
                            

                            if (! nrf24_write (nrf, tx_buffer, sizeof (tx_buffer)))
                            {
                                printf ("TX: FAILURE (%s) FAIL\n", tx_buffer);
                            } else
                            {
                                request_bumper_state = 0;
                                printf ("TX: %s\n", tx_buffer);
                            }
                        }
                        if(!bumper_flag){
                            sent_bumper_hit = false;
                        }

                    } else {
                        // transmit_count = 0;
                        request_bumper_state = 0;
                        nrf24_listen(nrf);
                        radio_listning = true;
                    }
                    

                // }
                    




                //----------------------------------------------------------------------------------------
                // motor speed update
                //----------------------------------------------------------------------------------------
                motor_update_ticks++;

                if (motor_update_ticks >= (SYSCLOCK_HZ /MOTOR_SPEED_UPDATE_FREQ)) {
                    
                    motor_update_ticks = 0;
                    
                    if (bumper_flag) {
                        left_motor_control(0);
                        right_motor_control(0);
                    } else {
                        left_motor_control(left_motor_speed);
                        right_motor_control(right_motor_speed);
                    }
                }
            }

            















            //------------------------------------------end---------------------------------------------
        }
    }
}












        // } else {
        //     pacer_wait ();
            

        //     // static char rx_buffer[RADIO_PAYLOAD_SIZE + 1];
        //     // static char tx_buffer[RADIO_PAYLOAD_SIZE + 1];

        //     // update tick counter
        //     ticks++;
        //     sleep_ticks++;

        //     if (sleep_ticks >= PACER_RATE / SLEEP_REQ_CHECK_FREQ) {

        //         // check wether sleep mode has been enabled
        //         sleep_button_check(&sleep_flag, &sleep_button_press_flag, &sleep_button_relesed, sleep_mode_enable, sleep_mode_disable);

        //         //re-set sleep mode ticks
        //         sleep_ticks = 0;
        //     }




        //     //----------------------------------------------------------------
        //     // if sleep is selected halt program
        //     if (sleep_flag) {
        //         return;
        //     }

        //     LED_signal_ticks++;
        //     batt_tick++;
            

        //     //----------------------------------------------------------------------------------------
        //     //increment paused period for bumper contact
        //     //----------------------------------------------------------------------------------------
        //     if (bumper_flag) {
        //         if (bumper_pause_count >= (SLEEP_PERIOD * SYSCLOCK_HZ) / 2) {
        //             bumper_pause_count = 0;
        //             bumper_flag = 0;
        //             set_all_LED(0);
        //         }
        //         bumper_pause_count++;
        //     }


        //     //----------------------------------------------------------------------------------------
        //     //check battery voltage level
        //     //----------------------------------------------------------------------------------------

        //     if (batt_tick >= SYSCLOCK_HZ/ BATT_VOLTAGE_CHECK_FREQ) {

        //         batt_tick = 0;

        //         // checks there is sufficient battery voltage
        //         check_batt_voltage(dissable_high_power_draw, enable_high_power_draw, &adc, &power_insuffisient_flag, &previous_power_state); 
        //     }

        //     //----------------------------------------------------------------------------------------
        //     // check for bumper collision
        //     //----------------------------------------------------------------------------------------

        //     if (ticks >= SYSCLOCK_HZ/ BUMPER_CHECK_FREQ) {
                
                
        //         check_bumper_collision(&bumper_flag);//, tx_buffer, sizeof(tx_buffer));
                
                
                
        //         // snprintf (tx_buffer, sizeof(tx_buffer), "T\r\n");

                
            


        //     }

        //     radio_tx_ticks++;
        //     radio_rx_ticks++;

        //     if (radio_tx_ticks >= SYSCLOCK_HZ / RADIO_TRANSMIT_FREQ) {

        //         radio_tx_ticks = 0;

        //         char tx_buffer[RADIO_PAYLOAD_SIZE + 1];

        //         // check_bumper_collision(&bumper_flag, tx_buffer, sizeof(tx_buffer));
        //         if (bumper_flag) {
        //             //pio_output_high (LED_ERROR_PIO);
        //             //*bumper_flag = 1;
        //             snprintf (tx_buffer, sizeof(tx_buffer), "T\r\n");
        //         } else {
        //             // pio_output_low(LED_ERROR_PIO);
        //             // *bumper_flag = 0;
        //             snprintf (tx_buffer, sizeof(tx_buffer), "F\r\n");
        //         }

        //         snprintf (tx_buffer, sizeof(tx_buffer), "T\r\n");


        //         if (!nrf24_write (nrf, tx_buffer, RADIO_PAYLOAD_SIZE)) {
        //             // pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_LOW);
        //             // delay_ms(20); 
        //             // pio_config_set (LED_ERROR_PIO, PIO_OUTPUT_HIGH);
        //         }
                
        //     }

        //     if (radio_rx_ticks >= SYSCLOCK_HZ / RADIO_RECEVE_FREQ) {
                
        //         radio_rx_ticks = 0;

        //         char rx_buffer[RADIO_PAYLOAD_SIZE + 1];
                
        //         uint8_t rx_bytes;  

        //         int* res;

        //         rx_bytes = nrf24_read (nrf, rx_buffer, RADIO_PAYLOAD_SIZE);

        //         if (rx_bytes != 0)
        //         {
        //             rx_buffer[rx_bytes] = 0;
        //             printf ("%s\n", rx_buffer);
        //             res = StringToInt(rx_buffer, 2);
        //             printf("= %d %d\n", res[0], res[1]);
        //             pio_output_toggle (LED_INFO_PIO);
        //             left_motor_control(res[0] * 10);
        //             right_motor_control(res[1] * 10);
        //         }

        //         char buffer[RADIO_PAYLOAD_SIZE + 1];  
        //     }
            




        //     //----------------------------------------------------------------------------------------
        //     // check the radio channel
        //     //----------------------------------------------------------------------------------------
        //     if (ticks >= SYSCLOCK_HZ / RADIO_CHANNEL_CHECK_FREQ) {
        //         //
        //         uint8_t sel_channel = 0;

        //         // find the selected user chanel
        //         sel_channel = read_radio_channel_select();
        //         if (current_channel != sel_channel) {
        //             current_channel = sel_channel; //----------------------------do later-----------------------
        //             radio_change_channel(nrf, current_channel);
        //         }
        //     }
















































        //}
        





        // uint16_t data[1]; // moved

        // checks there is sufficient battery voltage
        // check_batt_voltage(dissable_high_power_draw, enable_high_power_draw, &adc, bumper_flag); 
        // char rx_buffer[RADIO_PAYLOAD_SIZE + 1];
        // char tx_buffer[RADIO_PAYLOAD_SIZE + 1];
        // uint8_t rx_bytes;



        

        // rx_bytes = nrf24_read (nrf, rx_buffer, RADIO_PAYLOAD_SIZE);

        // if (rx_bytes != 0)
        // {
        //     rx_buffer[rx_bytes] = 0;
        //     printf ("%s\n", rx_buffer);
        //     res = StringToInt(rx_buffer, 2);
        //     printf("= %d %d\n", res[0], res[1]);
        //     // pio_output_toggle (LED_STATUS_PIO);
        //     left_motor_control(res[0] * 10);
        //     right_motor_control(res[1] * 10);
        // }


        // check_bumper_collision(&bumper_flag, tx_buffer, sizeof(tx_buffer));

        // radio_tx(nrf, tx_buffer);

        

// LED_INFO_PIO, 1);
//         }


        // uint16_t data[1];
        // adc_read(adc, data, sizeof (data));
        // if (data[0] < V_CHECK_ADC_THRESHOLD){
        //     pio_output_toggle (LED_ERROR_PIO);
        // } else {
        //     pio_output_high (LED_ERROR_PIO);
        // }
        // // delay_ms(100);

//     }

//     return 0;


// }