/*
 * HCSR04.c
 *
 * Created on: Apr 7, 2026
 * Author: Yhommy
 */

#include "HCSR04.h"
#define DISTANCE_LIMIT 4000

void HCSR04_INIT(HCSR04_t *HCSR04) {
	//Reset Trigger Pin
	HAL_GPIO_WritePin(HCSR04->TrigPort, HCSR04->TrigPin, GPIO_PIN_RESET);

	// Start Timer Interrupts
	HAL_TIM_Base_Start_IT(HCSR04->TriggerHtim);
	HAL_TIM_Base_Start(HCSR04->EchoHtim);
	HAL_TIM_IC_Start(HCSR04->EchoHtim, HCSR04->EchoChannel1);
	HAL_TIM_IC_Start(HCSR04->EchoHtim, HCSR04->EchoChannel2);
}

void HCSR04_TRIGGER(HCSR04_t *HCSR04) {
	// Set TRIG High
	HAL_GPIO_WritePin(HCSR04->TrigPort, HCSR04->TrigPin, GPIO_PIN_SET);

	uint32_t start_time = __HAL_TIM_GET_COUNTER(HCSR04->EchoHtim);

	// Delay 10 us
	while ((__HAL_TIM_GET_COUNTER(HCSR04->EchoHtim) - start_time) < 10)
		;

	// Reset TRIG Low
	HAL_GPIO_WritePin(HCSR04->TrigPort, HCSR04->TrigPin, GPIO_PIN_RESET);
}

void HCSR04_TmrElapsed_Handler(HCSR04_t *HCSR04, TIM_HandleTypeDef *htim) {
	if (htim == HCSR04->TriggerHtim) {
		HCSR04_TRIGGER(HCSR04);
	}
}

void HCSR04_Update(HCSR04_t *HCSR04) {

	uint16_t Fall = __HAL_TIM_GET_COMPARE(HCSR04->EchoHtim,
			HCSR04->EchoChannel2);
	uint16_t Rise = __HAL_TIM_GET_COMPARE(HCSR04->EchoHtim,
			HCSR04->EchoChannel1);

	if (Fall >= Rise) {
		HCSR04->PulseWidth = Fall - Rise;
	} else {
		HCSR04->PulseWidth = (65535 - Rise) + Fall + 1;
	}

	float dist_mm = (HCSR04->PulseWidth*10.0) / 58.0;

	if (dist_mm > DISTANCE_LIMIT) {
		HCSR04->Distance = DISTANCE_LIMIT;
	} else {
		HCSR04->Distance = dist_mm;
	}
}
