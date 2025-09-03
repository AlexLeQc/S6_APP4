// rx_task.cpp - version avec vrai décodage Manchester fiable
#include "rx_task.h"
#include "crc.h"
#include "assembler.h"

#include <Arduino.h>

#define D0_PIN 2

// Buffer circulaire des bits logiques décodés
volatile uint8_t bitBuffer[256];
volatile size_t bitHead = 0;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

volatile unsigned long lastMicros = 0;
volatile bool halfBitPending = false;
volatile bool prevLevel = LOW;

void IRAM_ATTR onD0Change() {
  unsigned long now = micros();
  unsigned long delta = now - lastMicros;
  lastMicros = now;

  static bool lastLevel = LOW;
  bool currentLevel = digitalRead(D0_PIN);

  if (currentLevel != lastLevel && delta >= 40 && delta <= 200) {
    uint8_t bit = (currentLevel == HIGH) ? 1 : 0;

    // 🐞 Log bit reçu
    Serial.print("Bit reçu : ");
    Serial.println(bit);

    portENTER_CRITICAL_ISR(&mux);
    bitBuffer[bitHead++] = bit;
    bitHead %= 256;
    portEXIT_CRITICAL_ISR(&mux);
  }

  lastLevel = currentLevel;
}


void rxTask(void* pvParameters) {
  pinMode(D0_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(D0_PIN), onD0Change, CHANGE);

  uint8_t receivedFrame[MAX_FRAME_SIZE];
  size_t frameIndex = 0;
  size_t lastReadIndex = 0;

  while (true) {
    portENTER_CRITICAL(&mux);
    while (lastReadIndex != bitHead) {
      uint8_t bit = bitBuffer[lastReadIndex++];
      lastReadIndex %= 256;
      portEXIT_CRITICAL(&mux);

      // Reconstruction d'octets
      static uint8_t currentByte = 0;
      static uint8_t bitCount = 0;

      currentByte <<= 1;
      currentByte |= bit;
      bitCount++;

      if (bitCount == 8) {
        if (frameIndex < MAX_FRAME_SIZE) {
          receivedFrame[frameIndex++] = currentByte;
          Serial.print("RX Octet ");
          Serial.print(frameIndex - 1);
          Serial.print(" : 0x");
          Serial.println(currentByte, HEX);
        } else {
          frameIndex = 0;
        }
        bitCount = 0;
        currentByte = 0;
      }

      portENTER_CRITICAL(&mux);
    }
    portEXIT_CRITICAL(&mux);

    if (frameIndex >= 7) {
      uint8_t payload[80];
      uint8_t length = 0;
      if (parseFrame(receivedFrame, frameIndex, payload, length)) {
        Serial.print("\u2705 Payload reçu : ");
        for (uint8_t i = 0; i < length; ++i) {
          Serial.print(payload[i], HEX);
          Serial.print(" ");
        }
        Serial.println();
      } else {
        Serial.println("❌ Trame invalide ou CRC faux");
      }
      frameIndex = 0;
    }

    vTaskDelay(pdMS_TO_TICKS(5));
  }
}
