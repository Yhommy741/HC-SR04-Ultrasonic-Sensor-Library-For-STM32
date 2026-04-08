# HC-SR04-Ultrasonic-Sensor-Library-For-STM32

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
- Configure two channels for input capture
- Channel 1: Rising edge detection (direct mode)
- Channel 2: Falling edge detection (indirect mode)
- Timer frequency should provide microsecond resolution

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
    
    // Optional: Read distance data periodically
    if(htim == &htim3) {  // Observer timer
        // Process distance measurement
        float distance = UltrasonicSensor.Distance;
        // Your application code here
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
#include "main.h"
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
    MX_TIM3_Init();  // Observer timer
    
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
        // Update distance measurement
        HCSR04_Update(&UltrasonicSensor);
        
    }
}

// Timer interrupt callback
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {

    // Send Trigg Pulse
    HCSR04_TmrElapsed_Handler(&UltrasonicSensor, htim);
    
    // Read Data at Constant Frequency
    if(htim == &htim3) {
        float current_distance = UltrasonicSensor.Distance;
    }
}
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
Updates the distance calculation based on the latest pulse width measurement.

## Configuration Notes

- **Distance Range**: 2cm - 400cm (4000mm limit set in library)
- **Measurement Accuracy**: ±3mm
- **Timer Resolution**: Ensure microsecond resolution for accurate timing
- **Trigger Frequency**: Recommended 50-100ms between measurements
- **Distance Calculation**: Uses the formula: `distance = (pulse_width * 10.0) / 58.0`

## Troubleshooting

1. **No distance readings**: Check timer configuration and input capture setup
2. **Inaccurate readings**: Verify timer frequency and echo pin connections
3. **Constant maximum readings**: Check for obstacles or sensor orientation
4. **Intermittent readings**: Ensure stable power supply and proper grounding

## License

This library is provided under the same license terms as your project.