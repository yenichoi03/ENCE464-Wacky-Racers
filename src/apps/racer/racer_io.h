#ifndef RACER_IO_H
#define RACER_IO_H


void bumper_init(void);
void check_bumper_collision(int *bumper_flag);//, char* bumper_tx_buffer, uint buffer_len);
void sleep_button_check(bool *sleep_flag, bool *sleep_button_press, bool *change_ready, void (*sleep_activate)(void), void (*sleep_deactivate)(void));
uint8_t read_radio_channel_select(void);
void set_all_LED(bool state);
void LED_display_status(int power_insuffisient_flag, int bumper_flag);

#endif