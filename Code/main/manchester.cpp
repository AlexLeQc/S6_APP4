#include "manchester.h"

static uint8_t _manchesterPin;
static const uint16_t BIT_DURATION_US = 100; // 100 µs pour un bit (à ajuster)
#define M0_PIN 4 // GPIO d'émission


void initManchester(uint8_t pin) {
  _manchesterPin = pin;
  pinMode(_manchesterPin, OUTPUT);
  digitalWrite(_manchesterPin, LOW);
}

#define HALF_BIT_US 100

void sendManchesterBit(uint8_t bit) {
  if (bit == 0) {
    digitalWrite(M0_PIN, HIGH);
    delayMicroseconds(HALF_BIT_US);
    digitalWrite(M0_PIN, LOW);
    delayMicroseconds(HALF_BIT_US);
  } else {
    digitalWrite(M0_PIN, LOW);
    delayMicroseconds(HALF_BIT_US);
    digitalWrite(M0_PIN, HIGH);
    delayMicroseconds(HALF_BIT_US);
  }
}


void sendManchesterByte(uint8_t byte) {
  for (int i = 7; i >= 0; --i) {
    uint8_t bit = (byte >> i) & 0x01;
    sendManchesterBit(bit);
  }
}

void sendManchesterBuffer(const uint8_t* buffer, size_t length) {
  for (size_t i = 0; i < length; ++i) {
    sendManchesterByte(buffer[i]);
  }
}