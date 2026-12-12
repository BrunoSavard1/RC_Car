
/*
  ESP32 RC Car with BMI323 Accelerometer
*/

#include "Arduino.h"

#include <esp_now.h>
#include <WiFi.h>
#include <Wire.h>
#include <math.h>
#include <string.h>

#include <ArduinoJson.h>
#include "Adafruit_NeoPixel.h"

#include "user_define.h"
#include "rc_car.h"


// BMI323 REGISTERS 
#define BMI323_ADDR        0x68

#define BMI323_CHIP_ID     0x00
#define BMI323_STATUS      0x02
#define BMI323_ACC_X       0x03
#define BMI323_ACC_CONF    0x20
#define BMI323_CMD         0x7E

#define BMI323_SOFT_RESET  0xDEAF
#define BMI323_EXPECTED_ID 0x0043

#define BMI323_ACC_CONFIG  0x7008

#define ACC_SCALE          16384.0f

// Detection du renversement
#define ROLLOVER_THRESHOLD 45.0f
#define ROLLOVER_RESET     35.0f

#define TILT_CONFIRM_TIME  300


// GLOBAL VARIABLES 

bool LED_STATE = false;
bool IMU_ERROR = true;

bool previousSeState = true;
bool currentSeState = true;

bool tiltDetected = true;

static unsigned long lastIMUReading = 0;
static unsigned long IMUInterval = 20;

static unsigned long lastBatteryCheck = 0;
static unsigned long BatteryCheckInterval = 30000;

static bool previousTiltDetected = true;

// Confirmation de l'inclinaison
static bool tiltTiming = false;
static unsigned long tiltStartTime = 0;


// PERIPHERALS 

Adafruit_NeoPixel pixelsBattery(
    NEOPIXEL_BATTERY_NUMBER,
    NEOPIXEL_BATTERY_PIN,
    NEO_GRB + NEO_KHZ800
);


// ESP-NOW DATA 

typedef struct struct_message {
    char command[256];
} struct_message;

struct_message incomingMessage;

uint8_t peerAddress[] = {
    0xDC, 0x54, 0x75, 0xC0, 0x83, 0xCC
};


// I2C WRITE

bool bmi323WriteRegister(uint8_t reg, uint16_t value) {

    Wire.beginTransmission(BMI323_ADDR);

    Wire.write(reg);
    Wire.write((uint8_t)(value & 0xFF));
    Wire.write((uint8_t)(value >> 8));

    return Wire.endTransmission() == 0;
}


// I2C READ

bool bmi323ReadRegister(uint8_t reg, uint16_t &value) {

    Wire.beginTransmission(BMI323_ADDR);
    Wire.write(reg);

    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    if (Wire.requestFrom(
        (uint16_t)BMI323_ADDR,
        (size_t)4,
        true
    ) != 4) {
        return false;
    }

    // Deux dummy bytes
    Wire.read();
    Wire.read();

    uint8_t lowByte = Wire.read();
    uint8_t highByte = Wire.read();

    value = ((uint16_t)highByte << 8) | lowByte;

    return true;
}


// READ ACCELEROMETER

bool bmi323ReadAcceleration(int16_t &ax, int16_t &ay, int16_t &az) {

    Wire.beginTransmission(BMI323_ADDR);
    Wire.write(BMI323_ACC_X);

    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    if (Wire.requestFrom(
        (uint16_t)BMI323_ADDR,
        (size_t)8,
        true
    ) != 8) {
        return false;
    }

    // Deux dummy bytes
    Wire.read();
    Wire.read();

    uint8_t xLow = Wire.read();
    uint8_t xHigh = Wire.read();

    uint8_t yLow = Wire.read();
    uint8_t yHigh = Wire.read();

    uint8_t zLow = Wire.read();
    uint8_t zHigh = Wire.read();

    ax = (int16_t)(((uint16_t)xHigh << 8) | xLow);
    ay = (int16_t)(((uint16_t)yHigh << 8) | yLow);
    az = (int16_t)(((uint16_t)zHigh << 8) | zLow);

    return true;
}


// BMI323 INITIALIZATION 

void bmi323Setup() {

    Serial.println();
    Serial.println("INITIALISATION BMI323");

    Wire.begin(BMI323_SDA, BMI323_SCL);
    Wire.setClock(100000);

    Serial.printf(
        "I2C : SDA %d / SCL %d\n",
        BMI323_SDA,
        BMI323_SCL
    );

    delay(50);

    // Soft reset
    Serial.println("BMI323 SOFT RESET");

    if (!bmi323WriteRegister(BMI323_CMD, BMI323_SOFT_RESET)) {

        Serial.println("ERREUR SOFT RESET");

        IMU_ERROR = true;
        tiltDetected = true;

        return;
    }

    delay(100);

    // Chip ID
    uint16_t chipID = 0;

    if (!bmi323ReadRegister(BMI323_CHIP_ID, chipID)) {

        Serial.println("ERREUR LECTURE CHIP ID");

        IMU_ERROR = true;
        tiltDetected = true;

        return;
    }

    Serial.printf("CHIP ID : 0x%04X\n", chipID);

    if ((chipID & 0x00FF) != BMI323_EXPECTED_ID) {

        Serial.println("MAUVAIS CHIP ID");

        IMU_ERROR = true;
        tiltDetected = true;

        return;
    }

    Serial.println("BMI323 DETECTE");

    // Configuration accelerometre
    Serial.println("CONFIGURATION ACCELEROMETRE");

    if (!bmi323WriteRegister(BMI323_ACC_CONF, BMI323_ACC_CONFIG)) {

        Serial.println("ERREUR CONFIGURATION");

        IMU_ERROR = true;
        tiltDetected = true;

        return;
    }

    delay(100);

    uint16_t configReadback = 0;

    if (!bmi323ReadRegister(BMI323_ACC_CONF, configReadback)) {

        Serial.println("ERREUR VERIFICATION CONFIG");

        IMU_ERROR = true;
        tiltDetected = true;

        return;
    }

    Serial.printf("ACC CONF : 0x%04X\n", configReadback);

    if (configReadback != BMI323_ACC_CONFIG) {

        Serial.println("CONFIGURATION INCORRECTE");

        IMU_ERROR = true;
        tiltDetected = true;

        return;
    }

    IMU_ERROR = false;
    tiltDetected = false;

    tiltTiming = false;

    Serial.println("BMI323 INITIALISE AVEC SUCCES");
}


// BUZZER 

void updateTiltBuzzer() {

    static bool buzzerOn = false;
    static unsigned long lastChange = 0;

    unsigned long now = millis();

    // Ne pas interferer avec l'alarme LOCK
    if (lockMode) {
        return;
    }

    if (!tiltDetected) {

        if (buzzerOn) {
            noTone(BUZZER_PIN);
            buzzerOn = false;
        }

        return;
    }

    // Bips rapides : 80 ms ON / 80 ms OFF
    if (now - lastChange >= 80) {

        if (buzzerOn) {
            noTone(BUZZER_PIN);
            buzzerOn = false;
        }
        else {
            tone(BUZZER_PIN, BUZZER_FREQ);
            buzzerOn = true;
        }

        lastChange = now;
    }
}


// TILT DETECTION 

void updateTiltDetection(float tiltAngle) {

    unsigned long now = millis();

    // La voiture n'est pas encore detectee comme renversee
    if (!tiltDetected) {

        if (tiltAngle >= ROLLOVER_THRESHOLD) {

            if (!tiltTiming) {
                tiltTiming = true;
                tiltStartTime = now;
            }

            else if (now - tiltStartTime >= TILT_CONFIRM_TIME) {

                tiltDetected = true;
                tiltTiming = false;

                Serial.println("RENVERSEMENT DETECTE");

                rcCar_stop();
            }
        }

        else {
            tiltTiming = false;
        }
    }

    // La voiture est deja detectee comme renversee
    else {

        if (tiltAngle <= ROLLOVER_RESET) {

            if (!tiltTiming) {
                tiltTiming = true;
                tiltStartTime = now;
            }

            else if (now - tiltStartTime >= TILT_CONFIRM_TIME) {

                tiltDetected = false;
                tiltTiming = false;

                Serial.println("VOITURE REDRESSEE");
            }
        }

        else {
            tiltTiming = false;
        }
    }
}


// BMI323 READING 

void bmi323Read() {

    uint16_t status = 0;

    // Verification du registre STATUS
    if (!bmi323ReadRegister(BMI323_STATUS, status)) {

        Serial.println("ERREUR LECTURE STATUS");

        IMU_ERROR = true;
        tiltDetected = true;
        tiltTiming = false;

        rcCar_stop();

        return;
    }

    // Bit 7 : donnees accelerometre pretes
    if ((status & (1 << 7)) == 0) {
        return;
    }

    int16_t ax, ay, az;

    if (!bmi323ReadAcceleration(ax, ay, az)) {

        Serial.println("ERREUR LECTURE BMI323");

        IMU_ERROR = true;
        tiltDetected = true;
        tiltTiming = false;

        rcCar_stop();

        return;
    }

    IMU_ERROR = false;

    // Conversion en g
    float x = (float)ax / ACC_SCALE;
    float y = (float)ay / ACC_SCALE;
    float z = (float)az / ACC_SCALE;

    // Detection de mouvement en mode LOCK
    updateLockMovement(x, y, z);

    // Calcul de l'inclinaison
    float horizontalAcceleration = sqrtf(x * x + y * y);

    float tiltAngle = atan2f(
        horizontalAcceleration,
        z
    ) * 180.0f / PI;

    // Detection du renversement
    updateTiltDetection(tiltAngle);

    // Gestion du buzzer
    updateTiltBuzzer();

    // Affichage des donnees
    Serial.printf(
        "AX : %.2f g | AY : %.2f g | AZ : %.2f g | ANGLE : %.1f deg | TILT : %s\n",
        x,
        y,
        z,
        tiltAngle,
        tiltDetected ? "OUI" : "NON"
    );
}


// SETUP 

void setup() {

    // Buzzer
    pinMode(BUZZER_PIN, OUTPUT);
    noTone(BUZZER_PIN);

    // Serial
    Serial.begin(115200);

#if DEBUG
    delay(3000);

    Serial.println();
    Serial.println("DEMARRAGE RC CAR");

#endif

    // Test buzzer
    Serial.println("TEST BUZZER GPIO8");

    tone(BUZZER_PIN, BUZZER_FREQ);
    delay(1000);
    noTone(BUZZER_PIN);

    Serial.println("FIN TEST BUZZER");

    // Moteurs et NeoPixel
    rcCar_setup();

    // BMI323
    bmi323Setup();

    if (IMU_ERROR) {

        Serial.println("ERREUR BMI323");
        Serial.println("VEHICULE BLOQUE");

        rcCar_stop();
        noTone(BUZZER_PIN);
    }

    // WiFi
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    Serial.print("ESP32 MAC Address: ");
    Serial.println(WiFi.macAddress());

    // ESP-NOW
    if (esp_now_init() != ESP_OK) {

        Serial.println("ERREUR INITIALISATION ESP-NOW");

        rcCar_stop();

        return;
    }

    esp_now_register_recv_cb(onDataRecv);

    // Telecommande
    esp_now_peer_info_t peerInfo = {};

    uint8_t remoteMac[] = {
        0xDC, 0x54, 0x75, 0xC0, 0x83, 0xCC
    };

    memcpy(peerInfo.peer_addr, remoteMac, 6);

    peerInfo.channel = 0;
    peerInfo.encrypt = false;
    peerInfo.ifidx = WIFI_IF_STA;

    Serial.println("AJOUT TELECOMMANDE");

    if (esp_now_add_peer(&peerInfo) != ESP_OK) {

        Serial.println("ERREUR AJOUT TELECOMMANDE");

        rcCar_stop();

        return;
    }

    // Batterie
    getBatteryPercentage();

    lastBatteryCheck = millis();

    Serial.println("RC CAR PRET");
}


// MAIN LOOP

void loop() {

    // Lecture BMI323
    if (millis() - lastIMUReading >= IMUInterval) {

        lastIMUReading = millis();

        bmi323Read();
    }

    // Changement etat renversement
    if (tiltDetected != previousTiltDetected) {

        previousTiltDetected = tiltDetected;

        if (tiltDetected) {

            Serial.println("MOTEURS BLOQUES");

            rcCar_stop();
        }
        else {

            Serial.println("MOTEURS AUTORISES");
        }
    }

    // Verification batterie
    if (millis() - lastBatteryCheck >= BatteryCheckInterval) {

        lastBatteryCheck = millis();

        getBatteryPercentage();
    }

    // Animation NeoPixel
    updateDrivingNeoPixel();
}
