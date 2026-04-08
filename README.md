# HC-SR04-Ultrasonic-Sensor-Library-For-STM32

A simple and efficient library for interfacing HC-SR04 ultrasonic distance sensors with STM32 microcontrollers using HAL (Hardware Abstraction Layer).

## Features

- Easy-to-use API for HC-SR04 ultrasonic sensor
- Non-blocking distance measurement using timer interrupts  
- Input capture for precise echo pulse width measurement using `HAL_TIM_ReadCapturedValue()`
- Automatic trigger pulse generation (10μs)
- Distance calculation with 400cm maximum range
- Compatible with all STM32 series microcontrollers

## Hardware Connections

| HC-SR04 Pin | STM32 Connection | Description |
|-------------|------------------|-------------|
| VCC | 5V | Power supply |
| GND | GND | Ground |
| Trig | GPIO Output | Trigger pulse output |
| Echo | Timer Input Capture Pin | Echo pulse input |

## Timer Configuration

### Trigger Timer
- Configure as basic timer interrupt
- Set period for desired measurement frequency
- Enable timer interrupt

### Echo Timer (e.g., TIM1)
- Configure for input capture
- Channel 1: Rising edge detection (direct mode)
- Channel 2: Falling edge detection (indirect mode)
- Timer frequency should provide microsecond resolution
- The library uses `HAL_TIM_ReadCapturedValue()` to get pulse width directly

## How to Use This Library

### 1. Include the Library

```c
#include "HCSR04.h"
```

### 2. Define Hardware Configuration

In your `main.h` file, define the hardware connections:

```c
// Hardware pin definitions
#define ULTRASONIC_TRIG_PORT GPIOC
#define ULTRASONIC_TRIG_PIN GPIO_PIN_1
#define ULTRASONIC_TRIGGER_HTIM &htim6
#define ULTRASONIC_ECHO_HTIM &htim1
#define ULTRASONIC_TIM_CHANNEL_1 TIM_CHANNEL_1
#define ULTRASONIC_TIM_CHANNEL_2 TIM_CHANNEL_2
```

### 3. Initialize the Sensor Structure

```c
// Declare the sensor structure
HCSR04_t UltrasonicSensor;

// Configure the sensor parameters
UltrasonicSensor.TrigPort = ULTRASONIC_TRIG_PORT;
UltrasonicSensor.TrigPin = ULTRASONIC_TRIG_PIN;
UltrasonicSensor.TriggerHtim = ULTRASONIC_TRIGGER_HTIM;
UltrasonicSensor.EchoHtim = ULTRASONIC_ECHO_HTIM;
UltrasonicSensor.EchoChannel1 = ULTRASONIC_TIM_CHANNEL_1;
UltrasonicSensor.EchoChannel2 = ULTRASONIC_TIM_CHANNEL_2;
```

### 4. Initialize the Library

```c
// Initialize the HC-SR04 sensor
HCSR04_INIT(&UltrasonicSensor);
```

### 5. Set Up Timer Interrupt Handler

Add the timer interrupt handler to handle automatic triggering:

```c
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    // Handle HC-SR04 trigger timing
    HCSR04_TmrElapsed_Handler(&UltrasonicSensor, htim);
    
    // Optional: Process distance data periodically
    if(htim == &htim3) {  // Observer timer
        float current_distance = UltrasonicSensor.Distance;
        // Your application logic here
    }
}
```

### 6. Update Distance Measurements

In your main loop, continuously update the distance readings:

```c
while (1) {
    // Update distance calculation
    HCSR04_Update(&UltrasonicSensor);
    
    // Access measured distance
    float distance_mm = UltrasonicSensor.Distance;
    uint32_t pulse_width = UltrasonicSensor.PulseWidth;
    
    // Your application logic here
    if (distance_mm < 100.0) {
        // Object detected within 10cm
    }
}
```



## Complete Example

```c
/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "dma.h"
#include "usart.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "HCSR04.h"
#include "serial_frame.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

// State of Machine
enum {
	Setup, KalmanPos, KalmanVelo, KalmanAccel, KalmanSpringDamper
};

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
HCSR04_t UltrasonicSensor;
SerialFrame serial_frame;
int16_t Mode;
float RawData;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_TIM1_Init();
  MX_TIM6_Init();
  MX_TIM3_Init();
  MX_LPUART1_UART_Init();
  /* USER CODE BEGIN 2 */

	// Setup Ultrasonic Sensor Pin ---------------------------
	UltrasonicSensor.TrigPort = ULTRASONIC_TRIG_PORT;
	UltrasonicSensor.TrigPin = ULTRASONIC_TRIG_PIN;
	UltrasonicSensor.TriggerHtim = ULTRASONIC_TRIGGER_HTIM;
	UltrasonicSensor.EchoHtim = ULTRASONIC_ECHO_HTIM;
	UltrasonicSensor.EchoChannel1 = ULTRASONIC_TIM_CHANNEL_1;
	UltrasonicSensor.EchoChannel2 = ULTRASONIC_TIM_CHANNEL_2;
	HCSR04_INIT(&UltrasonicSensor);
	//--------------------------------------------------------

	// Observer Timer Interrupt ------------------------------
	HAL_TIM_Base_Start_IT(&htim3);
	//--------------------------------------------------------

	// Serial Frame ------------------------------------------
	SerialFrame_Init(&serial_frame, &hlpuart1, 37, 'N');
	// Tx
	SerialFrame_AddTxField(&serial_frame, SERIAL_TYPE_FLOAT, &RawData,
			"RawData");
	// Rx
	SerialFrame_AddRxField(&serial_frame, SERIAL_TYPE_INT16, &Mode, "Mode");
	// Start Recieve
	SerialFrame_StartReceive(&serial_frame);
	//--------------------------------------------------------

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1) {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		HCSR04_Update(&UltrasonicSensor);

	}
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

// Observer
void ReadData(TIM_HandleTypeDef *htim) {
	if (htim == &htim3) {
		RawData = UltrasonicSensor.Distance;
		SerialFrame_BuildTxFrame(&serial_frame);
		SerialFrame_Transmit(&serial_frame);
	}
}

// Timer Interrupt
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {

	HCSR04_TmrElapsed_Handler(&UltrasonicSensor, htim);
	ReadData(htim);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
	if (huart == &hlpuart1) {
		// Parse received frame
		SerialFrame_ParseRxFrame(&serial_frame);

		// Start receiving again
		SerialFrame_StartReceive(&serial_frame);

	}
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */


```

## API Reference

### Data Structure

```c
typedef struct {
    GPIO_TypeDef *TrigPort;      // Trigger pin port
    uint16_t TrigPin;            // Trigger pin number
    TIM_HandleTypeDef *TriggerHtim; // Trigger timer handle
    TIM_HandleTypeDef *EchoHtim;    // Echo timer handle
    uint16_t EchoChannel1;       // Echo timer channel 1 (rising edge)
    uint16_t EchoChannel2;       // Echo timer channel 2 (falling edge)
    uint32_t PulseWidth;         // Measured pulse width in timer ticks
    float Distance;              // Calculated distance in millimeters
} HCSR04_t;
```

### Functions

#### `void HCSR04_INIT(HCSR04_t *HCSR04)`
Initializes the HC-SR04 sensor and starts necessary timers.

#### `void HCSR04_TRIGGER(HCSR04_t *HCSR04)`
Sends a 10μs trigger pulse to the sensor.

#### `void HCSR04_TmrElapsed_Handler(HCSR04_t *HCSR04, TIM_HandleTypeDef *htim)`
Timer interrupt handler for automatic triggering. Call this in `HAL_TIM_PeriodElapsedCallback()`.

#### `void HCSR04_Update(HCSR04_t *HCSR04)`
Updates the distance calculation based on the latest pulse width measurement using `HAL_TIM_ReadCapturedValue()`.

## Configuration Notes

- **Distance Range**: 2cm - 400cm (400cm limit set in library)
- **Measurement Accuracy**: ±3mm
- **Timer Resolution**: Ensure microsecond resolution for accurate timing
- **Trigger Frequency**: Recommended 50-100ms between measurements
- **Distance Calculation**: Uses the formula: `distance = (pulse_width * 10.0) / 58.0`

