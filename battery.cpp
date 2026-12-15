#include "battery.h"
#include "config.h"
#include <math.h>

void batteryBegin() {
  pinMode(BAT_ADC_PIN, INPUT);
  analogSetPinAttenuation(BAT_ADC_PIN, ADC_11db);
}

float readBatteryVoltage() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) {
    sum += analogReadMilliVolts(BAT_ADC_PIN);
    delayMicroseconds(200);
  }
  return ((sum / 16.0f) / 1000.0f) * BAT_DIV_RATIO;
}

int getBatteryPercent() {
  float pct = ((readBatteryVoltage() - BAT_MIN_V) / (BAT_MAX_V - BAT_MIN_V)) * 100.0f;
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return (int)lroundf(pct);
}
