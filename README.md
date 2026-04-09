# HC-SR04-Ultrasonic-Sensor-Library-For-STM32

A simple and efficient library for interfacing HC-SR04 ultrasonic distance sensors with STM32 microcontrollers using HAL (Hardware Abstraction Layer).

## Features

- Easy-to-use API for HC-SR04 ultrasonic sensor
- Non-blocking distance measurement using timer interrupts  
- Input capture interrupts for automatic pulse width measurement
- Automatic distance calculation when echo pulse is received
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
- Channel 2: Falling edge detection (indirect mode) with interrupt enabled
- Timer frequency should provide microsecond resolution
- The library uses input capture interrupts to automatically calculate pulse width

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

### 5. Set Up Timer Interrupt Handlers

Add the timer interrupt handlers for automatic triggering and input capture:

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

// Input Capture Callback for echo pulse measurement
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    HCSR04_IC_CaptureCallback(&UltrasonicSensor, htim);
}
```

### 6. Access Distance Measurements

The library automatically calculates distance when the echo pulse is captured:

```c
while (1) {
    // Distance is automatically updated via input capture callback
    // Access the current distance reading
    float distance_mm = UltrasonicSensor.Distance;
    uint32_t pulse_width = UltrasonicSensor.PulseWidth;
  
    HAL_Delay(10);
}
```



## Complete Example

```c
#include "main.h"
#include "tim.h"
#include "gpio.h"
#include "HCSR04.h"

// Global variables
HCSR04_t UltrasonicSensor;

int main(void) {
    // HAL and peripheral initialization
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_TIM1_Init();  // Echo timer
    MX_TIM6_Init();  // Trigger timer
    MX_TIM3_Init();  // Observer timer (optional)
    
    // Configure HC-SR04 sensor
    UltrasonicSensor.TrigPort = ULTRASONIC_TRIG_PORT;
    UltrasonicSensor.TrigPin = ULTRASONIC_TRIG_PIN;
    UltrasonicSensor.TriggerHtim = ULTRASONIC_TRIGGER_HTIM;
    UltrasonicSensor.EchoHtim = ULTRASONIC_ECHO_HTIM;
    UltrasonicSensor.EchoChannel1 = ULTRASONIC_TIM_CHANNEL_1;
    UltrasonicSensor.EchoChannel2 = ULTRASONIC_TIM_CHANNEL_2;
    
    // Initialize the sensor
    HCSR04_INIT(&UltrasonicSensor);
    
    // Start observer timer
    HAL_TIM_Base_Start_IT(&htim3);
    
    while (1) {
    }
}

// Timer interrupt callbacks
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    HCSR04_TmrElapsed_Handler(&UltrasonicSensor, htim);
    
    if(htim == &htim3) {
        // Process distance data every timer period
        float current_distance = UltrasonicSensor.Distance;
        // Your processing logic here
    }
}

// Input Capture Callback
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    HCSR04_IC_CaptureCallback(&UltrasonicSensor, htim);
}
```

### Functions

#### `void HCSR04_INIT(HCSR04_t *HCSR04)`
Initializes the HC-SR04 sensor and starts necessary timers.

#### `void HCSR04_TRIGGER(HCSR04_t *HCSR04)`
Sends a 10μs trigger pulse to the sensor.

#### `void HCSR04_TmrElapsed_Handler(HCSR04_t *HCSR04, TIM_HandleTypeDef *htim)`
Timer interrupt handler for automatic triggering. Call this in `HAL_TIM_PeriodElapsedCallback()`.

#### `void HCSR04_IC_CaptureCallback(HCSR04_t *HCSR04, TIM_HandleTypeDef *htim)`
Input capture callback that automatically calculates distance when echo pulse is received. Call this in `HAL_TIM_IC_CaptureCallback()`.

## Configuration Notes

- **Distance Range**: 2cm - 400cm (400cm limit set in library)
- **Measurement Accuracy**: ±3mm
- **Timer Resolution**: Ensure microsecond resolution for accurate timing
- **Trigger Frequency**: Recommended 50-100ms between measurements
- **Distance Calculation**: Uses the formula: `distance = (pulse_width * 10.0) / 58.0`

