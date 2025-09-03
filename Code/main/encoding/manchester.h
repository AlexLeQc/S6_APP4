#ifndef MANCHESTER_H
#define MANCHESTER_H

#include <Arduino.h>

void initManchester(uint8_t pin);
void sendManchesterBit(uint8_t bit);
void sendManchesterByte(uint8_t byte);
void sendManchesterBuffer(const uint8_t* buffer, size_t length);

#endif