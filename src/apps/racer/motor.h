//code for motors




#ifndef MOTOR_H
#define MOTOR_H


typedef enum Motor_decay_mode {
    SLOW,
    FAST
} Decay_mode;

typedef enum H_bridge {
    ENABLE,
    DISSABLE
} H_bridge_enable;


void init_motors(void);
void set_H_bridge_enable(H_bridge_enable H_bridge_set_enable);

void left_motor_control(int speed);

void right_motor_control(int speed);

#endif