#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include <Arduino.h>

const uint8_t MAX_PAYLOAD_SIZE = 80;
const uint8_t MAX_FRAME_SIZE = 1 + 1 + 2 + MAX_PAYLOAD_SIZE + 2 + 1; // préambule + start + header + payload + crc + end

size_t assembleFrame(uint8_t* frameOut, const uint8_t* payload, uint8_t payloadLength, uint8_t typeFlags);
bool parseFrame(const uint8_t* frameIn, size_t length, uint8_t* payloadOut, uint8_t& payloadLen);

#endif