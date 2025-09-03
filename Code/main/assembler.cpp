#include "assembler.h"
#include "crc.h"
#include <string.h>

size_t assembleFrame(uint8_t* frameOut, const uint8_t* payload, uint8_t payloadLength, uint8_t typeFlags) {
  if (payloadLength > MAX_PAYLOAD_SIZE) return 0;

  size_t i = 0;

  frameOut[i++] = 0x55;          // Preambule
  frameOut[i++] = 0x7E;          // Start

  frameOut[i++] = typeFlags;     // Type + Flags
  frameOut[i++] = payloadLength; // Longueur payload

  memcpy(&frameOut[i], payload, payloadLength); // Payload
  i += payloadLength;

  uint16_t crc = computeCRC16(&frameOut[2], 2 + payloadLength); // CRC sur ENTÊTE + PAYLOAD
  frameOut[i++] = (crc >> 8) & 0xFF; // CRC MSB
  frameOut[i++] = crc & 0xFF;        // CRC LSB

  frameOut[i++] = 0xFE;          // End

  return i; // taille totale de la trame
}

bool parseFrame(const uint8_t* frameIn, size_t length, uint8_t* payloadOut, uint8_t& payloadLen) {
  if (length < 7) return false; // Trame minimale

  if (frameIn[0] != 0x55 || frameIn[1] != 0x7E || frameIn[length - 1] != 0xFE) {
    return false;
  }

  uint8_t typeFlags = frameIn[2];
  uint8_t len = frameIn[3];
  if (len > MAX_PAYLOAD_SIZE || length != (7 + len - 1)) return false;

  uint16_t receivedCRC = (frameIn[4 + len] << 8) | frameIn[5 + len];
  uint16_t computedCRC = computeCRC16(&frameIn[2], 2 + len);

  if (receivedCRC != computedCRC) {
    return false;
  }

  memcpy(payloadOut, &frameIn[4], len);
  payloadLen = len;

  return true;
}
