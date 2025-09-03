// tx_task.cpp - version simple avec Manchester en digitalWrite
#include "tx_task.h"
#include "assembler.h"
#include "manchester.h"
#include <Arduino.h>

#define M0_PIN 4 // GPIO d'émission

// Durée d'un demi-bit Manchester (en µs)
#define HALF_BIT_US 100

void txTask(void* pvParameters) {
  pinMode(M0_PIN, OUTPUT);
  digitalWrite(M0_PIN, LOW);

  uint8_t payload[] = {0x42, 0x37};
  uint8_t frame[MAX_FRAME_SIZE];

  while (true) {
    size_t len = assembleFrame(frame, payload, sizeof(payload), 0x01);
    Serial.print("Envoi trame (" + String(len) + " octets)\n");

    for (size_t i = 0; i < len; ++i) {
      sendManchesterByte(frame[i]);
    }

    delay(1000); // une trame par seconde
  }
}
