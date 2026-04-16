#include "measurement.h"

#include <Arduino.h>

// Pin mapping (can be changed in main.cpp if needed)
extern const int ADC_PIN;
extern const int SEL0;
extern const int SEL1;
extern const int SEL2;
extern const int SEL3;

namespace {
// ADC scaling:
// - ESP32 ADC is 12-bit by default (0..4095) when using analogRead.
// - The input voltage must be within the ADC input range (usually up to ~3.3V).
// - If measuring a battery (e.g., up to 16V), use an external resistor divider.
// Configure the divider ratio below.
constexpr float kAdcVref = 3.30f;
constexpr float kAdcMaxCounts = 4095.0f;

// Example divider ratio:
// If you use R1 (top) = 100k and R2 (bottom) = 20k, then Vadc = Vbat * (R2/(R1+R2)) = Vbat * 0.1667
// So Vbat = Vadc * ((R1+R2)/R2) = Vadc * 6.0
constexpr float kDividerScale = 6.0f;
}

void MeasurementEngine::begin() {
  pinMode(SEL0, OUTPUT);
  pinMode(SEL1, OUTPUT);
  pinMode(SEL2, OUTPUT);
  pinMode(SEL3, OUTPUT);

  // Ensure a defined state.
  digitalWrite(SEL0, LOW);
  digitalWrite(SEL1, LOW);
  digitalWrite(SEL2, LOW);
  digitalWrite(SEL3, LOW);

  pinMode(ADC_PIN, INPUT);

  // Optional: configure ADC attenuation for higher input range on ADC pin.
  // This does not replace the need for a resistor divider for battery measurement.
  analogSetPinAttenuation(ADC_PIN, ADC_11db);
}

void MeasurementEngine::selectBattery(uint8_t batteryId) {
  // batteryId is 1..16, DEMUX channel is 0..15.
  uint8_t ch = (batteryId - 1) & 0x0F;

  // DEMUX select logic:
  // S0 is LSB, S3 is MSB.
  digitalWrite(SEL0, (ch & 0x01) ? HIGH : LOW);
  digitalWrite(SEL1, (ch & 0x02) ? HIGH : LOW);
  digitalWrite(SEL2, (ch & 0x04) ? HIGH : LOW);
  digitalWrite(SEL3, (ch & 0x08) ? HIGH : LOW);

  // Small settle time may be required depending on analog front-end.
  // Keep this short to remain non-blocking for the main loop; the task uses vTaskDelay.
  ets_delay_us(200);
}

uint16_t MeasurementEngine::readAdcRaw() {
  return static_cast<uint16_t>(analogRead(ADC_PIN));
}

float MeasurementEngine::readVoltageAveraged100() {
  uint32_t sum = 0;
  for (int i = 0; i < 100; i++) {
    sum += readAdcRaw();
    ets_delay_us(200);
  }

  float avgCounts = static_cast<float>(sum) / 100.0f;
  float vadc = (avgCounts / kAdcMaxCounts) * kAdcVref;
  float vbat = vadc * kDividerScale;
  return vbat;
}
