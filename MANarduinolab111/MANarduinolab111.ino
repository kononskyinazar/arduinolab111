#include <RTClib.h>

struct SensorSet { uint8_t light, pir, led; };
const SensorSet SETS[] = {{A1, 6, 12}, {A0, 5, 8}};
const int LIGHT_MIN = 600, LIGHT_MAX = 700;

const char *const DAYS[] = {
  "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};
const char *const MONTHS[] = {
  "January", "February", "March", "April", "May", "June",
  "July", "August", "September", "October", "November", "December"
};

RTC_DS3231 rtc;

const char *ordinal(uint8_t d) {
  if (d >= 11 && d <= 13) return "th";
  static const char *const s[] = {"th", "st", "nd", "rd"};
  return d % 10 < 4 ? s[d % 10] : "th";
}

void print2(uint8_t v) {
  if (v < 10) Serial.print('0');
  Serial.print(v);
}

void printClock() {
  Wire.beginTransmission(0x68);
  const DateTime t = Wire.endTransmission() == 0 ? rtc.now() : DateTime(2000, 0, 0);
  if (t.month() < 1 || t.month() > 12 || t.dayOfTheWeek() > 6) {
    Serial.println(F("RTC unavailable"));
    return;
  }
  Serial.print(DAYS[t.dayOfTheWeek()]);
  Serial.print(F(", "));
  Serial.print(t.day());
  Serial.print(ordinal(t.day()));
  Serial.print(F(" of "));
  Serial.print(MONTHS[t.month() - 1]);
  Serial.print(F(", "));
  print2(t.hour());
  Serial.print(':');
  print2(t.minute());
  Serial.println();
}

void setup() {
  Serial.begin(9600);
  Serial.println(F("boot"));
  for (const SensorSet &s : SETS) pinMode(s.led, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  Wire.setWireTimeout(3000, true);
  if (!rtc.begin()) Serial.println(F("RTC not found, check SDA=A4 SCL=A5"));
  else {
    const DateTime built(F(__DATE__), F(__TIME__));
    if (rtc.lostPower() || rtc.now() < built) rtc.adjust(built);
  }
}

void loop() {
  static uint32_t lastSample, lastPrint;
  const uint32_t now = millis();
  if (now - lastSample < 50) return;
  lastSample = now;

  const bool report = now - lastPrint >= 500;
  if (report) {
    lastPrint = now;
    printClock();
  }

  bool anyOn = false;
  for (uint8_t i = 0; i < 2; i++) {
    const int light = analogRead(SETS[i].light);
    const bool on = light >= LIGHT_MIN && light <= LIGHT_MAX;
    digitalWrite(SETS[i].led, on);
    anyOn |= on;
    if (!report) continue;
    Serial.print(F("SET")); Serial.print(i + 1);
    Serial.print(F(" -> Light: ")); Serial.print(light);
    Serial.print(on ? F(" | LED: ON") : F(" | LED: OFF"));
    Serial.println(digitalRead(SETS[i].pir) ? F(" | PIR: HIGH") : F(" | PIR: LOW"));
  }
  digitalWrite(LED_BUILTIN, anyOn);
}
