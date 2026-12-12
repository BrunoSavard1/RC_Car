
#ifndef USER_DEFINE_H
#define USER_DEFINE_H

// Camera pins (camera not used)
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    6
#define XCLK_GPIO_NUM     10
#define SIOD_GPIO_NUM     40
#define SIOC_GPIO_NUM     39

#define Y9_GPIO_NUM       41
#define Y8_GPIO_NUM       11
#define Y7_GPIO_NUM       12
#define Y6_GPIO_NUM       14
#define Y5_GPIO_NUM       16
#define Y4_GPIO_NUM       18
#define Y3_GPIO_NUM       17
#define Y2_GPIO_NUM       15
#define VSYNC_GPIO_NUM    38
#define HREF_GPIO_NUM     5
#define PCLK_GPIO_NUM     13


// Board IOs
#define NEOPIXEL_BATTERY_PIN 4
#define NEOPIXEL_BATTERY_NUMBER 1
#define ADC_BATTERY_PIN 1
#define LIGHTS_PIN 43

#define MAX_VOLTAGE 4.2
#define MIN_VOLTAGE 3.5

#define BATTERY_RED_THRESHOLD 20
#define BATTERY_YELLOW_THRESHOLD 50

// Headlights
#define HIGH_BEAM_POWER 100
#define LOW_BEAM_POWER 50

// Motors
#define RIGHT_MOTOR_FWD 2
#define RIGHT_MOTOR_BWD 45
#define LEFT_MOTOR_FWD 44
#define LEFT_MOTOR_BWD 42

// Buzzer
#define BUZZER_PIN 8
#define BUZZER_FREQ 4200
#define BUZZER_DUTY 128

// BMI323
#define BMI323_SDA 40
#define BMI323_SCL 39

// Tilt detection
#define TILT_THRESHOLD 40.0
#define TILT_RESET_THRESHOLD 35.0
#define TILT_BUZZER_THRESHOLD 45.0

// Button
#define BUTTON_PIN 0

// NeoPixel
#define NEOPIXEL_BRIGHTNESS 100

// Debug
#define DEBUG 1

#endif
