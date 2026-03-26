#include <Arduino.h>

#define POTENTIOMETER_INPUT_PIN 32
#define RPWM_PIN 25
#define LPWM_PIN 26

// ----- Configuration -----
#define ADC_MAX        4095     // ESP32 ADC resolution (12-bit)
#define SAMPLE_COUNT   10       // Moving average window
#define DEADBAND       10       // Ignore changes smaller than this
#define STABLE_TIME_MS 50       // Time value must be stable
#define STOP_MOTOR_VALUE 300

// ----- Variables -----
int samples[SAMPLE_COUNT];
int sampleIndex = 0;
long sampleSum = 0;

int lastStableValue = 0;
int lastRawValue = 0;
unsigned long lastChangeTime = 0;

void readPotentiometerValue();
void rotateMotor();

void setup() {
  Serial.begin(115200);

  analogReadResolution(12);

  for (int i = 0; i < SAMPLE_COUNT; i++) {
    samples[i] = analogRead(POTENTIOMETER_INPUT_PIN);
    sampleSum += samples[i];
  }

  lastStableValue = sampleSum / SAMPLE_COUNT;
}

void loop() {
  readPotentiometerValue();
  rotateMotor();

}

void readPotentiometerValue() {
  int raw = analogRead(POTENTIOMETER_INPUT_PIN);
  Serial.print("raw: ");
  Serial.print(raw);

  // Moving average filter
  sampleSum -= samples[sampleIndex];
  samples[sampleIndex] = raw;
  sampleSum += raw;
  sampleIndex = (sampleIndex + 1) % SAMPLE_COUNT;

  int filtered = sampleSum / SAMPLE_COUNT;

  // Detect meaningful change
  if (abs(filtered - lastRawValue) > DEADBAND) {
    lastChangeTime = millis();
    lastRawValue = filtered;
  }

  // Value considered stable after STABLE_TIME_MS
  if ((millis() - lastChangeTime) > STABLE_TIME_MS) {
    if (abs(filtered - lastStableValue) > DEADBAND) {
      lastStableValue = filtered;
    }
  }
}

void rotateMotor() {
  Serial.print(" lastStable: ");
  Serial.println(lastStableValue);
  if(lastStableValue <= STOP_MOTOR_VALUE) {
    analogWrite(LPWM_PIN, 0);
  } else {
    analogWrite(LPWM_PIN, map(lastStableValue, STOP_MOTOR_VALUE, ADC_MAX, 0, 255));
  }
}

