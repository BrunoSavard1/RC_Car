
#include "rc_car.h"
#include "Arduino.h"
#include "driver/mcpwm.h"
#include "Adafruit_NeoPixel.h"
#include <ArduinoJson.h>
#include <Wire.h>
#include <math.h>
#include <string.h>
#include "user_define.h"

#define BUZZER_CHANNEL 1
#define BUZZER_RESOLUTION 8

extern bool LED_STATE;
extern bool previousSeState;
extern bool currentSeState;
extern bool tiltDetected;
extern Adafruit_NeoPixel pixelsBattery;

typedef struct struct_message {
    char command[256];
} struct_message;

extern struct_message incomingMessage;

const int lights_pwm_channel = 0;

int lights_power = HIGH_BEAM_POWER;

// MODE LOCK

bool lockMode = false;

static bool lockAlarmTriggered = false;
static bool lockCalibrationReady = false;

static unsigned long lockStartTime = 0;

static bool alarmBuzzerOn = false;

static float lockBaseX = 0;
static float lockBaseY = 0;
static float lockBaseZ = 0;

static float lockSumX = 0;
static float lockSumY = 0;
static float lockSumZ = 0;

static int lockCalibrationSamples = 0;
static int lockMovementSamples = 0;

static bool previousUState = true;

// NEOPIXEL CONDUITE

static int neoPixelThrottle = 0;
static int previousNeoPixelThrottle = 0;

static unsigned long brakeEffectUntil = 0;
static unsigned long lastBrakeBlink = 0;
static unsigned long lastNeoPixelUpdate = 0;

static uint8_t brakeLevel = 0;

static bool brakeFlashing = false;
static bool brakeLedOn = true;
static bool neoPixelInitialized = false;

// PWM CONVERSION

static uint8_t percentToPWM(int percent) {
    percent = constrain(percent, 0, 100);
    return (uint8_t)map(percent, 0, 100, 0, 255);
}

// ACTIVATION LOCK

static void toggleLockMode() {

    lockMode = !lockMode;

    rcCar_stop();

    neoPixelThrottle = 0;
    previousNeoPixelThrottle = 0;
    brakeEffectUntil = 0;

    lockAlarmTriggered = false;
    alarmBuzzerOn = false;

    ledcWrite(BUZZER_CHANNEL, 0);
    ledcDetachPin(BUZZER_PIN);

    if (lockMode) {

        lockStartTime = millis();

        lockCalibrationReady = false;

        lockSumX = 0;
        lockSumY = 0;
        lockSumZ = 0;

        lockCalibrationSamples = 0;
        lockMovementSamples = 0;

        Serial.println("MODE LOCK ACTIVE");
        Serial.println("VEHICULE BLOQUE");
        Serial.println("ALARME EN ATTENTE DE MOUVEMENT");

    }
    else {

        Serial.println("MODE LOCK DESACTIVE");
        Serial.println("VEHICULE DEVERROUILLE");

    }
}

// DETECTION MOUVEMENT LOCK

void updateLockMovement(float x, float y, float z) {

    if (!lockMode) {
        return;
    }

    unsigned long now = millis();

    if (now - lockStartTime < 1000) {
        return;
    }

    // Calibration de la position de depart
    if (!lockCalibrationReady) {

        lockSumX += x;
        lockSumY += y;
        lockSumZ += z;

        lockCalibrationSamples++;

        if (lockCalibrationSamples >= 10) {

            lockBaseX = lockSumX / lockCalibrationSamples;
            lockBaseY = lockSumY / lockCalibrationSamples;
            lockBaseZ = lockSumZ / lockCalibrationSamples;

            lockCalibrationReady = true;

            Serial.println("POSITION DE REFERENCE ENREGISTREE");
        }

        return;
    }

    // Comparaison avec la position de reference
    float deltaX = x - lockBaseX;
    float deltaY = y - lockBaseY;
    float deltaZ = z - lockBaseZ;

    float movement = sqrtf(
        deltaX * deltaX +
        deltaY * deltaY +
        deltaZ * deltaZ
    );

    if (movement > 0.20f) {

        lockMovementSamples++;

        if (lockMovementSamples >= 3) {

            if (!lockAlarmTriggered) {
                Serial.println("MOUVEMENT DETECTE !");
                Serial.println("ALARME LOCK ACTIVE");
            }

            lockAlarmTriggered = true;
        }
    }
    else {

        lockMovementSamples = 0;
        lockAlarmTriggered = false;
    }
}

// ALARME LOCK

static void updateLockAlarm() {

    static unsigned long lastChange = 0;

    if (!lockMode || !lockAlarmTriggered) {

        if (alarmBuzzerOn) {

            ledcWrite(BUZZER_CHANNEL, 0);
            ledcDetachPin(BUZZER_PIN);

            alarmBuzzerOn = false;
        }

        return;
    }

    unsigned long now = millis();

    // Bips rapides : 60 ms ON / 60 ms OFF
    if (now - lastChange >= 60) {

        if (alarmBuzzerOn) {

            ledcWrite(BUZZER_CHANNEL, 0);
            ledcDetachPin(BUZZER_PIN);

            alarmBuzzerOn = false;
        }
        else {

            ledcSetup(
                BUZZER_CHANNEL,
                BUZZER_FREQ,
                BUZZER_RESOLUTION
            );

            ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);

            ledcWrite(BUZZER_CHANNEL, BUZZER_DUTY);

            alarmBuzzerOn = true;
        }

        lastChange = now;
    }
}

// COMMANDE NEOPIXEL

static void updateNeoPixelCommand(int y) {

    y = constrain(y, -100, 100);

    unsigned long now = millis();

    int previousSpeed = abs(previousNeoPixelThrottle);
    int currentSpeed = abs(y);

    bool sameDirection =
        (previousNeoPixelThrottle >= 0 && y >= 0) ||
        (previousNeoPixelThrottle < 0 && y < 0);

    if (sameDirection && previousSpeed - currentSpeed >= 6) {

        int speedDrop = previousSpeed - currentSpeed;

        brakeLevel = constrain(
            map(speedDrop, 6, 100, 70, 255),
            70,
            255
        );

        brakeFlashing = speedDrop >= 25;

        brakeEffectUntil = now + (
            brakeFlashing ? 800 : 350
        );

        lastBrakeBlink = now;
        brakeLedOn = true;
    }

    previousNeoPixelThrottle = y;
    neoPixelThrottle = y;
}

// ANIMATION NEOPIXEL

void updateDrivingNeoPixel() {

    if (!neoPixelInitialized) {
        return;
    }

    updateLockAlarm();

    unsigned long now = millis();

    if (now - lastNeoPixelUpdate < 20) {
        return;
    }

    lastNeoPixelUpdate = now;

    uint32_t color;

    // MODE LOCK : ROUGE FIXE
    if (lockMode) {

        color = pixelsBattery.Color(255, 0, 0);
    }

    // MARCHE ARRIERE : BLEU
    else if (neoPixelThrottle < 0) {

        int speed = abs(neoPixelThrottle);

        uint8_t blue = map(speed, 1, 100, 40, 255);

        color = pixelsBattery.Color(0, 30, blue);
    }

    // FREINAGE : BLANC
    else if (now < brakeEffectUntil) {

        if (brakeFlashing) {

            if (now - lastBrakeBlink >= 100) {

                brakeLedOn = !brakeLedOn;
                lastBrakeBlink = now;
            }

            if (brakeLedOn) {
                color = pixelsBattery.Color(
                    brakeLevel,
                    brakeLevel,
                    brakeLevel
                );
            }
            else {
                color = pixelsBattery.Color(0, 0, 0);
            }
        }

        else {

            uint8_t intensity = (
                (brakeEffectUntil - now) * brakeLevel / 350
            );

            color = pixelsBattery.Color(
                intensity,
                intensity,
                intensity
            );
        }
    }

    // ACCELERATION : VERT PROGRESSIF
    else if (neoPixelThrottle > 0) {

        int speed = neoPixelThrottle;

        uint8_t red = 130 - (130 * speed / 100);
        uint8_t green = 255 - (105 * speed / 100);
        uint8_t blue = 180 - (160 * speed / 100);

        color = pixelsBattery.Color(red, green, blue);
    }

    // VEHICULE IMMOBILE : VERT PALE
    else {

        color = pixelsBattery.Color(130, 255, 180);
    }

    pixelsBattery.setPixelColor(0, color);
    pixelsBattery.show();
}

// INITIALISATION

void rcCar_setup() {

    Serial.println("INIT MOTOR GPIO");

    mcpwm_gpio_init(MCPWM_UNIT_0, MCPWM0A, RIGHT_MOTOR_FWD);
    mcpwm_gpio_init(MCPWM_UNIT_0, MCPWM0B, RIGHT_MOTOR_BWD);
    mcpwm_gpio_init(MCPWM_UNIT_1, MCPWM1A, LEFT_MOTOR_FWD);
    mcpwm_gpio_init(MCPWM_UNIT_1, MCPWM1B, LEFT_MOTOR_BWD);

    Serial.println("INIT MOTOR PWM");

    mcpwm_config_t pwm_config;
    pwm_config.frequency = 5000;
    pwm_config.cmpr_a = 0;
    pwm_config.cmpr_b = 0;
    pwm_config.counter_mode = MCPWM_UP_COUNTER;
    pwm_config.duty_mode = MCPWM_DUTY_MODE_0;

    mcpwm_init(MCPWM_UNIT_0, MCPWM_TIMER_0, &pwm_config);
    mcpwm_init(MCPWM_UNIT_1, MCPWM_TIMER_1, &pwm_config);

    Serial.println("STOP MOTORS");

    rcCar_stop();

    Serial.println("INIT LIGHTS PWM");

    bool ledc_ok = ledcSetup(0, 5000, 8);
    Serial.printf("LEDC setup result: %d\n", ledc_ok);

    ledcAttachPin(LIGHTS_PIN, 0);

    Serial.println("LEDC PIN ATTACHED");

    ledcWrite(0, 0);

    Serial.println("LEDC READY");

    // INITIALISATION NEOPIXEL GPIO4

    Serial.println("INITIALISATION NEOPIXEL GPIO4");

    pixelsBattery.begin();
    pixelsBattery.setBrightness(NEOPIXEL_BRIGHTNESS);
    pixelsBattery.clear();

    pixelsBattery.setPixelColor(
        0,
        pixelsBattery.Color(130, 255, 180)
    );

    pixelsBattery.show();

    neoPixelInitialized = true;

    Serial.println("NEOPIXEL READY");

    Serial.println("RC CAR SETUP COMPLETE");
}

// ARRET MOTEURS

void rcCar_stop() {

    mcpwm_set_duty(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_OPR_A, 0);
    mcpwm_set_duty(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_OPR_B, 0);

    mcpwm_set_duty(MCPWM_UNIT_1, MCPWM_TIMER_1, MCPWM_OPR_A, 0);
    mcpwm_set_duty(MCPWM_UNIT_1, MCPWM_TIMER_1, MCPWM_OPR_B, 0);
}

// BATTERIE

void updateBatteryLED(int batteryPercentage) {

    Serial.println("NEOPIXEL CONDUITE - Batterie non affichee");
}

void getBatteryPercentage() {

    Serial.println("-------------- Reading battery voltage --------------");

    float voltage = analogRead(ADC_BATTERY_PIN) / 4095.0f * 3.3f * 2 + 0.24f;

    Serial.print("Voltage: ");
    Serial.println(voltage);

    int batteryPercentage = map(
        voltage * 1000,
        MIN_VOLTAGE * 1000,
        MAX_VOLTAGE * 1000,
        0,
        100
    );

    batteryPercentage = constrain(batteryPercentage, 0, 100);

    Serial.print("Battery Percentage: ");
    Serial.println(batteryPercentage);

    updateBatteryLED(batteryPercentage);
}

// ESP-NOW

void onDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {

    if (len <= 0 || len >= sizeof(incomingMessage.command)) {

        Serial.println("Error: Incoming data too large!");
        return;
    }

    memcpy(incomingMessage.command, incomingData, len);
    incomingMessage.command[len] = '\0';

    JsonDocument doc;

    DeserializationError error = deserializeJson(
        doc,
        incomingMessage.command
    );

    if (error) {

        Serial.print("deserializeJson() failed: ");
        Serial.println(error.f_str());

        return;
    }

    int x = 0;
    int y = 0;

    for (JsonPair kv : doc.as<JsonObject>()) {

        const char* key = kv.key().c_str();

        if (kv.value().is<bool>()) {

            if (strcmp(key, "Se") == 0) {

                previousSeState = currentSeState;
                currentSeState = kv.value().as<bool>();
            }

            if (!kv.value().as<bool>()) {

                if (strcmp(key, "Se") == 0) {

                    if (!currentSeState && previousSeState) {

                        Serial.println("SELECT button pressed, toggling lights");

                        toggleLights();
                    }
                }
                else if (strcmp(key, "U") == 0) {

                    bool currentUState = kv.value().as<bool>();

                    if (!currentUState && previousUState) {

                        toggleLockMode();
                    }

                    previousUState = currentUState;
                }
                else if (strcmp(key, "D") == 0) {

                    if (LED_STATE) {

                        Serial.println("Setting lights to low beam");

                        lights_power = LOW_BEAM_POWER;

                        ledcWrite(
                            lights_pwm_channel,
                            percentToPWM(lights_power)
                        );
                    }
                }
            }
            else if (strcmp(key, "U") == 0) {

                previousUState = true;
            }
        }
        else if (kv.value().is<int>()) {

            int analogValue = kv.value().as<int>();

            if (strcmp(key, "jLX") == 0) {
                x = analogValue;
            }
            else if (strcmp(key, "jRY") == 0) {
                y = analogValue;
            }
        }
    }

    rcCar_cmd(x, y);
}

// LUMIERES

void toggleLights() {

    if (LED_STATE) {

        ledcWrite(lights_pwm_channel, 0);

        LED_STATE = false;
    }
    else {

        ledcWrite(
            lights_pwm_channel,
            percentToPWM(lights_power)
        );

        LED_STATE = true;
    }
}

// CONTROLE MOTEURS

void rcCar_cmd(int x, int y) {

    if (tiltDetected || lockMode) {

        rcCar_stop();

        return;
    }

    Serial.printf("Direction: %d | Puissance: %d\n", x, y);

    if (abs(x) < 10) {
        x = 0;
    }

    if (abs(y) < 10) {
        y = 0;
    }

    updateNeoPixelCommand(y);

    if (x == 0 && y == 0) {

        rcCar_stop();

        return;
    }

    float turn = x * 0.5f;

    int duty_cycle_right = y - turn;
    int duty_cycle_left = y + turn;

    duty_cycle_right = constrain(duty_cycle_right, -100, 100);
    duty_cycle_left = constrain(duty_cycle_left, -100, 100);

    // MOTEUR DROIT

    if (duty_cycle_right > 0) {

        mcpwm_set_duty(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_OPR_A, duty_cycle_right);
        mcpwm_set_duty(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_OPR_B, 0);
    }
    else {

        mcpwm_set_duty(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_OPR_A, 0);
        mcpwm_set_duty(MCPWM_UNIT_0, MCPWM_TIMER_0, MCPWM_OPR_B, -duty_cycle_right);
    }

    // MOTEUR GAUCHE

    if (duty_cycle_left > 0) {

        mcpwm_set_duty(MCPWM_UNIT_1, MCPWM_TIMER_1, MCPWM_OPR_A, 0);
        mcpwm_set_duty(MCPWM_UNIT_1, MCPWM_TIMER_1, MCPWM_OPR_B, duty_cycle_left);
    }
    else {

        mcpwm_set_duty(MCPWM_UNIT_1, MCPWM_TIMER_1, MCPWM_OPR_A, -duty_cycle_left);
        mcpwm_set_duty(MCPWM_UNIT_1, MCPWM_TIMER_1, MCPWM_OPR_B, 0);
    }
}
