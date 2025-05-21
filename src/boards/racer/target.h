/** @file   target.h
    @author M. P. Hayes, UCECE
    @date   12 February 2018
    @brief
*/
#ifndef TARGET_H
#define TARGET_H

#include "mat91lib.h"

/* This is for the carhat (chart) board configured as a racer!  */

/* System clocks  */
#define F_XTAL 12.00e6
#define MCU_PLL_MUL 16
#define MCU_PLL_DIV 1

#define MCU_USB_DIV 2
/* 192 MHz  */
#define F_PLL (F_XTAL / MCU_PLL_DIV * MCU_PLL_MUL)
/* 96 MHz  */
#define F_CPU (F_PLL / 2)

/* TWI  */
#define TWI_TIMEOUT_US_DEFAULT 10000

/* USB  */
//#define USB_VBUS_PIO PA5_PIO
#define USB_CURRENT_MA 500

/* LEDs  */
#define LED_ERROR_PIO PA27_PIO
#define LED_STATUS_PIO PA29_PIO
#define LED_INFO_PIO PA4_PIO
#define LED_ACTIVE 0

/* General  */
#define APPENDAGE_PIO PA1_PIO
#define SERVO_PWM_PIO PA2_PIO
#define UBS_DETECT PB5_PIO
#define V_CHECK PA18_PIO
#define BUMPER_PIO PA20_PIO
#define MFET_PIO PB1_PIO

/* Button  */
#define BUTTON_PIO PA2_PIO
#define RADIO_CHANNEL_SWITCH_1 PA21_PIO
#define RADIO_CHANNEL_SWITCH_2 PA19_PIO
#define RADIO_CHANNEL_1 PA21_PIO
#define RADIO_CHANNEL_2 PA19_PIO
#define RADIO_CHANNEL_3 PA22_PIO
#define RADIO_CHANNEL_4 PA23_PIO



/* H-bridges   */
#define MOTOR_LEFT1_PWM_PIO PA7_PIO
#define MOTOR_LEFT2_PWM_PIO PB4_PIO
#define MOTOR_RIGHT1_PWM_PIO PA0_PIO
#define MOTOR_RIGHT2_PWM_PIO PA1_PIO
#define H_BRIDGE_ENABLE PA6_PIO

/* Radio  */
#define RADIO_CS_PIO PA11_PIO
#define RADIO_CE_PIO PA10_PIO
#define RADIO_IRQ_PIO PA9_PIO
#define RADIO_POWER_ENABLE_PIO PA8_PIO

/* LED tape  */
#define LEDTAPE_PIO PA26_PIO

#endif /* TARGET_H  */
