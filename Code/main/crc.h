#ifndef CRC_H
#define CRC_H

#include <Arduino.h>

uint16_t computeCRC16(const uint8_t* data, size_t length);

#endif