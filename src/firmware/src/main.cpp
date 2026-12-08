#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Adafruit_Fingerprint.h>
#include <ArduinoJson.h>

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("[DhvaniPay] Firmware toolchain OK.");
    Serial.printf("[DhvaniPay] setup() running on Core %d\n", xPortGetCoreID());
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}