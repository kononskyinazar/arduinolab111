// Uno R3: the LED is ON only for raw light readings from 600 through 700.
#include <Arduino.h>

const uint8_t LIGHT_PIN1 = A1;
const uint8_t LIGHT_PIN = A0;
const uint8_t PIR_PIN = 6; // Reported only; does not control the LED.
const uint8_t PIR_PIN2 = 5;
const uint8_t LED_PIN1 = 12;
const uint8_t LED_PIN = 8;
const int LIGHT_MIN = 600;
const int LIGHT_MAX = 700;
uint32_t lastSample = 0;
uint32_t lastPrint = 0;
uint32_t lastSample1 = 0;
uint32_t lastPrint1 = 0;

void setup() {
  pinMode(LED_PIN1, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_PIN1, LOW);
  digitalWrite(LED_BUILTIN, LOW);
  pinMode(PIR_PIN, INPUT);
  pinMode(PIR_PIN2, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.begin(9600);
  Serial.println(F("LED ON for Light (raw) 600-700 inclusive. PIR does not control LED."));
}

void loop() {
  const uint32_t now = millis();
  if (now - lastSample < 50UL) return;
  lastSample = now;

//sensor set 1
  const int light1 = analogRead(LIGHT_PIN1);
  const bool pirHigh1 = digitalRead(PIR_PIN) == HIGH;
  const bool ledOn1 = light1 >= LIGHT_MIN && light1 <= LIGHT_MAX;
  digitalWrite (LED_PIN1, ledOn1 ? HIGH : LOW);

  //sensor set2
  const int light2 = analogRead(LIGHT_PIN);
  const bool pirHigh2 = digitalRead(PIR_PIN2) == HIGH;
  const bool ledOn2 = light2 >= LIGHT_MIN && light2 <= LIGHT_MAX;
  digitalWrite (LED_PIN, ledOn2 ? HIGH : LOW);

  digitalWrite (LED_BUILTIN, (ledOn1 || ledOn2) ? HIGH : LOW);


  if (now - lastPrint >= 500UL) {
    lastPrint = now;
    Serial.print(F("SET1 -> Light: "));
    Serial.print(light1);
    Serial.print(F(" | LED: "));
    Serial.print(ledOn1 ? F("ON") : F("OFF"));
    Serial.print(F(" | PIR: "));
    Serial.println(pirHigh1 ? F("HIGH") : F("LOW"));
    
    Serial.print(F("Set2 -> Light: "));
    Serial.print(light2);
    Serial.print(F(" | LED: "));
    Serial.print(ledOn2 ? F("ON") : F("OFF"));
    Serial.print(F(" | PIR: "));
    Serial.println(pirHigh2 ? F("HIGH") : F("LOW"));
  }
}