/*
 * HCSR04.h
 *
 *  Created on: Apr 7, 2026
 *      Author: Yhommy
 */

#ifndef INC_HCSR04_H_
#define INC_HCSR04_H_

#include "main.h"

typedef struct {
	GPIO_TypeDef *TrigPort;  		// Trigger pin port
	uint16_t TrigPin;  				// Trigger pin number
	TIM_HandleTypeDef *TriggerHtim;	// Trigger timer
	TIM_HandleTypeDef *EchoHtim; 	// Echo pin timer
	uint16_t EchoChannel1;  		// Echo pin timer channel 1
	uint16_t EchoChannel2;  		// Echo pin timer channel 2
	uint32_t PulseWidth;  			// IC Pulse Width
	float Distance;  				// Distance in mm
} HCSR04_t;

// HC-SR04 functions
void HCSR04_INIT(HCSR04_t *HCSR04);
void HCSR04_TRIGGER(HCSR04_t *HCSR04);
void HCSR04_TmrElapsed_Handler(HCSR04_t *HCSR04, TIM_HandleTypeDef *htim);
void HCSR04_IC_CaptureCallback(HCSR04_t *HCSR04, TIM_HandleTypeDef *htim);

#endif /* INC_HCSR04_H_ */
