#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include "BluetoothSerial.h"

// BNO055 on the default ESP32 I2C pins: SDA = GPIO21, SCL = GPIO22.
// Address is 0x28 (ADR pin low) or 0x29 (ADR pin high).
static const uint8_t BNO055_ADDRESS = 0x28;
static const uint32_t SAMPLE_PERIOD_MS = 10;  // 100 Hz

// Active-high push button: wire it between 3.3V and GPIO16.
// The internal pull-down keeps the pin LOW while the button is released.
static const uint8_t BUTTON_PIN = 16;

Adafruit_BNO055 bno(55, BNO055_ADDRESS, &Wire);
BluetoothSerial SerialBT;

void setup() {
  Serial.begin(115200);

  if (!bno.begin()) {
    Serial.println("BNO055 not found: check wiring and I2C address");
    while (true) {
      delay(1000);
    }
  }
  bno.setExtCrystalUse(true);

  pinMode(BUTTON_PIN, INPUT_PULLDOWN);

  SerialBT.begin("ESP32-Bluetooth");
  Serial.println("Bluetooth started, waiting for a client");
}

void loop() {
  static uint32_t lastSample = 0;
  uint32_t now = millis();
  if (now - lastSample < SAMPLE_PERIOD_MS) {
    return;
  }
  lastSample = now;

  // Only record and transmit while the button is held down.
  if (digitalRead(BUTTON_PIN) != HIGH) {
    return;
  }

  // Linear acceleration in m/s^2, gravity removed.
  // Use Adafruit_BNO055::VECTOR_ACCELEROMETER instead to include gravity.
  imu::Vector<3> accel = bno.getVector(Adafruit_BNO055::VECTOR_ACCELEROMETER);

  // One CSV line per sample: time_ms,x,y,z
  char line[64];
  snprintf(line, sizeof(line), "%lu,%.3f,%.3f,%.3f\n",
           (unsigned long)now, accel.x(), accel.y(), accel.z());

  if (SerialBT.hasClient()) {
    SerialBT.print(line);
  }
  Serial.print(line);
}
