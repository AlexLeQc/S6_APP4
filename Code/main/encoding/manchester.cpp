#include "manchester.h"

static uint8_t _manchesterPin;
static const uint16_t BIT_DURATION_US = 100; // 100 µs pour un bit (à ajuster)

void initManchester(uint8_t pin) {
  _manchesterPin = pin;
  pinMode(_manchesterPin, OUTPUT);
  digitalWrite(_manchesterPin, LOW);
}

void sendManchesterBit(uint8_t bit) {
  if (bit == 0) {
    digitalWrite(_manchesterPin, HIGH);
    delayMicroseconds(BIT_DURATION_US / 2);
    digitalWrite(_manchesterPin, LOW);
  } else {
    digitalWrite(_manchesterPin, LOW);
    delayMicroseconds(BIT_DURATION_US / 2);
    digitalWrite(_manchesterPin, HIGH);
  }
  delayMicroseconds(BIT_DURATION_US / 2); // Durée totale du bit
}

void sendManchesterByte(uint8_t byte) {
  for (int i = 7; i >= 0; --i) {
    sendManchesterBit((byte >> i) & 0x01);
  }
}

void sendManchesterBuffer(const uint8_t* buffer, size_t length) {
  for (size_t i = 0; i < length; ++i) {
    sendManchesterByte(buffer[i]);
  }
}