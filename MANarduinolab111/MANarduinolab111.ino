#include <Adafruit_I2CDevice.h>
#include <RTClib.h>
#include <Wire.h>

struct SensorPins {
  uint8_t light;
  uint8_t pir;
  uint8_t led;
};

struct Sample {
  int light;
  bool pirHigh;
  bool ledOn;
};

constexpr SensorPins sensors[] = {
  {A1, 6, 12},
  {A0, 5, 8},
};
constexpr uint8_t SENSOR_COUNT = sizeof sensors / sizeof sensors[0];
constexpr int LIGHT_MIN = 600;
constexpr int LIGHT_MAX = 700;
constexpr uint8_t RTC_STATUS_REGISTER = 0x0F;
constexpr uint8_t RTC_OSCILLATOR_STOP = 0x80;

Adafruit_I2CDevice rtc(0x68, &Wire);
using RtcRegisters = uint8_t[RTC_STATUS_REGISTER + 1];

bool readRtc(RtcRegisters &registers) {
  const uint8_t firstRegister = 0;
  return rtc.write_then_read(&firstRegister, 1, registers, sizeof registers);
}

uint8_t toBcd(uint8_t value) {
  return (value / 10) * 16 + value % 10;
}

void printRtcTime() {
  RtcRegisters registers;
  if (!readRtc(registers) || (registers[RTC_STATUS_REGISTER] & RTC_OSCILLATOR_STOP)) {
    Serial.println(F("RTC unavailable"));
    return;
  }

  uint8_t hours = registers[2];
  if (hours & 0x40) {
    const uint8_t hour12 = ((hours >> 4) & 1) * 10 + (hours & 0x0F);
    hours = toBcd(hour12 % 12 + ((hours & 0x20) ? 12 : 0));
  }

  Serial.print(F("Time: "));
  const uint8_t time[] = {hours, registers[1], registers[0]};
  for (uint8_t i = 0; i < 3; ++i) {
    if (i > 0) {
      Serial.write(':');
    }
    Serial.write('0' + (time[i] >> 4));
    Serial.write('0' + (time[i] & 0x0F));
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("MANarduinolab111"));

  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  for (const SensorPins &pins : sensors) {
    pinMode(pins.pir, INPUT);
    pinMode(pins.led, OUTPUT);
    digitalWrite(pins.led, LOW);
  }

  Wire.setWireTimeout(5000, true);
  rtc.begin(false);
  RtcRegisters registers;
  if (readRtc(registers) && (registers[RTC_STATUS_REGISTER] & RTC_OSCILLATOR_STOP)) {
    const DateTime built(__DATE__, __TIME__);
    const uint8_t time[] = {
      0,
      toBcd(built.second()),
      toBcd(built.minute()),
      toBcd(built.hour()),
      RTC_DS3231::dowToDS3231(built.dayOfTheWeek()),
      toBcd(built.day()),
      toBcd(built.month()),
      toBcd(built.year() - 2000),
    };
    const uint8_t status[] = {
      RTC_STATUS_REGISTER,
      static_cast<uint8_t>(registers[RTC_STATUS_REGISTER] & ~RTC_OSCILLATOR_STOP),
    };
    if (rtc.write(time, sizeof time)) {
      rtc.write(status, sizeof status);
    }
  }
}

void loop() {
  static uint32_t lastSample = 0;
  static uint32_t lastPrint = 0;

  const uint32_t now = millis();
  if (now - lastSample < 50UL) {
    return;
  }
  lastSample = now;

  Sample samples[SENSOR_COUNT];
  bool anyLedOn = false;
  for (uint8_t i = 0; i < SENSOR_COUNT; ++i) {
    const SensorPins &pins = sensors[i];
    const int light = analogRead(pins.light);
    const bool ledOn = light >= LIGHT_MIN && light <= LIGHT_MAX;
    samples[i] = {light, digitalRead(pins.pir) == HIGH, ledOn};
    digitalWrite(pins.led, ledOn ? HIGH : LOW);
    anyLedOn = anyLedOn || ledOn;
  }
  digitalWrite(LED_BUILTIN, anyLedOn ? HIGH : LOW);

  if (now - lastPrint < 500UL) {
    return;
  }
  lastPrint = now;

  printRtcTime();
  for (uint8_t i = 0; i < SENSOR_COUNT; ++i) {
    const Sample &sample = samples[i];
    Serial.print('S');
    Serial.print(i + 1);
    Serial.print(F(" Light: "));
    Serial.print(sample.light);
    Serial.print(F(" | LED: "));
    Serial.print(sample.ledOn ? F("ON") : F("OFF"));
    Serial.print(F(" | PIR: "));
    Serial.println(sample.pirHigh ? F("HIGH") : F("LOW"));
  }
}
