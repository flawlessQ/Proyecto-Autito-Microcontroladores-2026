/*
 * motors.c
 *
 *  Created on: May 17, 2025
 *      Author: Chapi
 */
#include "Motores/motors.h"
#include <stddef.h>

void Motor_Init(s_motor *motor, void (*PWM_set)(e_direction, uint16_t), uint32_t max_value) {
	motor->direction = FREE_WHEEL;
	motor->setPWM = PWM_set;
	motor->maxValue = max_value;
	motor->vel = 0;
	motor->brakeTimeout = 0;
}


void Motor_Set_PER_Speed(s_motor *motor, int8_t speed) {
	if(motor->setPWM == NULL) return;

	if(speed > 100) speed = 100;
	if(speed < -100) speed = -100;

	if(speed == motor->vel) return;

	int32_t scaled = speed * (int32_t)(motor->maxValue) / 100;
	motor->vel = scaled;

	if(speed > 0){
		motor->direction = FORWARD;
		motor->setPWM(FORWARD, (uint16_t)scaled);
	} else if(speed < 0){
		motor->direction = BACKWARD;
		motor->setPWM(BACKWARD, (uint16_t)(-scaled));
	} else {
		motor->direction = FREE_WHEEL;
		motor->setPWM(FREE_WHEEL, 0);
	}
}

void Motor_Set_Break_10ms(s_motor *motor, uint8_t timeout) {
	if(motor->setPWM == NULL) return;

	motor->brakeTimeout = (timeout > 150) ? 150 : timeout;
	motor->direction = BRAKE;
	motor->setPWM(BRAKE, motor->maxValue);  // se asume brake con duty completo
}

void Motor_Break_Timeout(s_motor *motor) {
	if(motor->direction == BRAKE){
		if(motor->brakeTimeout > 0){
			motor->brakeTimeout--;
			if(motor->brakeTimeout == 0){
				motor->direction = FREE_WHEEL;
				motor->setPWM(FREE_WHEEL, 0);
			}
		}
	}
}


void Motor_Set_MaxValue(s_motor *motor, uint32_t value){
	motor->maxValue = value;
}
