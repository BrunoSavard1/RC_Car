
/*
 * Manette ESP32-S3 Feather
 * Communication ESP-NOW
 * Joystick gauche : direction
 * Joystick droit : puissance avant / arriere
 */

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

// --------------------------------------------------
// CONFIGURATION
// --------------------------------------------------

#define DELAY_MS 250

#define POT_MIN -100
#define POT_MAX 100

// Adresse MAC du vehicule
uint8_t peerAddress[] = {
  0x44, 0x1B, 0xF6, 0xC3, 0xDB, 0xFC
};

// --------------------------------------------------
// BOUTONS
// --------------------------------------------------

struct Button {
  const char* name;
  uint8_t pin;
};

Button buttons[] = {
  {"A", 8},       // A5
  {"B", 14},      // A4
  {"X", 16},      // A2
  {"Y", 15},      // A3
  {"RB", 18},     // A0
  {"LB", 13},     // D13
  {"RT", 36},     // SCK
  {"LT", 35},     // MOSI
  {"Se", 12},     // D12
  {"St", 17},     // A1
  {"LJB", 38},    // RX
  {"RJB", 39},    // TX
  {"U", 11},      // D11
  {"D", 9},       // D9
  {"L", 37},      // MISO
  {"R", 10}       // D10
};

const int BUTTON_COUNT = sizeof(buttons) / sizeof(buttons[0]);

// --------------------------------------------------
// JOYSTICKS
// --------------------------------------------------

// Joystick gauche : direction
#define JOY_LEFT_X 3     // SDA
#define JOY_LEFT_Y 4     // SCL

// Joystick droit : puissance
#define JOY_POWER 6      // D6

// --------------------------------------------------
// LECTURE JOYSTICK
// --------------------------------------------------

int readJoystick(int pin) {

  int value = analogRead(pin);

  int result = map(value, 0, 4095, POT_MIN, POT_MAX);

  return constrain(result, POT_MIN, POT_MAX);
}

// --------------------------------------------------
// INITIALISATION ESP-NOW
// --------------------------------------------------

void setup() {

  Serial.begin(115200);

  // Initialiser les boutons
  for (int i = 0; i < BUTTON_COUNT; i++) {
    pinMode(buttons[i].pin, INPUT);
  }

  // Resolution ADC
  analogReadResolution(12);

  // WiFi
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  Serial.println();
  Serial.println("Initialisation de la manette...");

  Serial.print("MAC manette : ");
  Serial.println(WiFi.macAddress());

  // Initialiser ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Erreur initialisation ESP-NOW");
    while (true) {
      delay(1000);
    }
  }

  // Ajouter le vehicule comme destinataire
  esp_now_peer_info_t peerInfo = {};

  memcpy(peerInfo.peer_addr, peerAddress, 6);

  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Erreur ajout du vehicule");
    while (true) {
      delay(1000);
    }
  }

  Serial.println("ESP-NOW initialise !");
  Serial.println("Manette prete !");
}

// --------------------------------------------------
// BOUCLE PRINCIPALE
// --------------------------------------------------

void loop() {

  // Creer le message JSON
  String msg = "{";

  // Envoyer les boutons
  for (int i = 0; i < BUTTON_COUNT; i++) {

    msg += "\"";
    msg += buttons[i].name;
    msg += "\":";

    msg += digitalRead(buttons[i].pin) ? "true" : "false";

    msg += ",";
  }

  // Joystick gauche : direction
  int jLX = readJoystick(JOY_LEFT_X);
  int jLY = readJoystick(JOY_LEFT_Y);

  // Joystick droit : puissance avant / arriere
  int jRY = readJoystick(JOY_POWER);

  // Ajouter les axes au JSON
  msg += "\"jLX\":";
  msg += jLX;

  msg += ",\"jLY\":";
  msg += jLY;

  msg += ",\"jRY\":";
  msg += jRY;

  msg += "}";

  // Envoyer le message ESP-NOW
  esp_err_t result = esp_now_send(
    peerAddress,
    (uint8_t*)msg.c_str(),
    msg.length()
  );

  // Affichage pour le debogage
  Serial.println(msg);

  if (result != ESP_OK) {
    Serial.println("Erreur envoi ESP-NOW");
  }

  delay(DELAY_MS);
}
