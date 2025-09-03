#include <Arduino.h>

// === CONFIGURATION ===
#define TX_PIN 15
#define RX_PIN 2
#define BIT_DURATION 500  // µs pour 1 kHz

// === TRAME ===
#define PREAMBLE 0xAA  // 10101010
#define START_BYTE 0x7E
#define END_BYTE 0x7F
#define MAX_PAYLOAD 80

// === RX ===
volatile uint32_t lastEdgeTime = 0;
volatile bool lastLevel = 0;
volatile uint8_t rxBits[1024];
volatile int rxBitIndex = 0;

// === TX ===
uint8_t testPayload[MAX_PAYLOAD] = "HELLO_MARS";
uint8_t frame[128];
int frameLen = 0;

// === UTILS ===
uint16_t crc16(const uint8_t *data, int len) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < len; i++) {
    crc ^= (uint16_t)data[i] << 8;
    for (int j = 0; j < 8; j++) {
      if (crc & 0x8000) crc = (crc << 1) ^ 0x1021;
      else crc <<= 1;
    }
  }
  return crc;
}

void sendManchesterBit(bool bit) {
  if (bit) {
    digitalWrite(TX_PIN, LOW);
    delayMicroseconds(BIT_DURATION / 2);
    digitalWrite(TX_PIN, HIGH);
  } else {
    digitalWrite(TX_PIN, HIGH);
    delayMicroseconds(BIT_DURATION / 2);
    digitalWrite(TX_PIN, LOW);
  }
  delayMicroseconds(BIT_DURATION / 2);
}

void sendByteManchester(uint8_t b) {
  for (int i = 7; i >= 0; i--) {
    sendManchesterBit((b >> i) & 0x01);
  }
}

void buildFrame(const uint8_t *payload, int len) {
  frameLen = 0;
  for (int i = 0; i < 4; i++) frame[frameLen++] = PREAMBLE;
  frame[frameLen++] = START_BYTE;
  frame[frameLen++] = len;
  for (int i = 0; i < len; i++) {
    frame[frameLen++] = payload[i];
  }
  uint16_t crc = crc16(payload, len);
  frame[frameLen++] = (crc >> 8) & 0xFF;
  frame[frameLen++] = crc & 0xFF;
  frame[frameLen++] = END_BYTE;
}

void IRAM_ATTR handleRX() {
  uint32_t now = micros();
  uint32_t delta = now - lastEdgeTime;
  lastEdgeTime = now;

  bool level = digitalRead(RX_PIN);
  if (delta > 400 && delta < 600) {
    rxBits[rxBitIndex++] = (level != lastLevel);  // bit détecté
    lastLevel = level;
  }

  if (rxBitIndex >= sizeof(rxBits)) {
    rxBitIndex = 0;
  }
}

// === TÂCHE TX ===
void TaskTX(void *pvParameters) {
  while (true) {
    buildFrame(testPayload, strlen((char *)testPayload));
    for (int i = 0; i < frameLen; i++) {
      sendByteManchester(frame[i]);
    }
    vTaskDelay(pdMS_TO_TICKS(1000)); // envoyer toutes les 1s
  }
}

// === TÂCHE RX ===
void TaskRX(void *pvParameters) {
  static uint8_t currentByte = 0;
  static int bitCount = 0;
  static uint8_t packet[128];
  static int packetIndex = 0;
  static bool inFrame = false;

  while (true) {
    if (rxBitIndex >= 8) {
      uint8_t localBits[1024];
      int localIndex = 0;

      noInterrupts();
      localIndex = rxBitIndex;
      memcpy(localBits, (const void*)rxBits, localIndex);
      rxBitIndex = 0;
      interrupts();

      for (int i = 0; i < localIndex; i++) {
        currentByte = (currentByte << 1) | localBits[i];
        bitCount++;

        if (bitCount == 8) {
          // Traitement d'un octet
          if (!inFrame && currentByte == START_BYTE) {
            inFrame = true;
            packetIndex = 0;
          } else if (inFrame && currentByte == END_BYTE) {
            inFrame = false;
            if (packetIndex >= 3) {
              int len = packet[0];
              if (packetIndex >= len + 3) {
                uint16_t receivedCrc = (packet[len + 1] << 8) | packet[len + 2];
                if (crc16(&packet[1], len) == receivedCrc) {
                  Serial.print("Trame reçue : ");
                  for (int j = 1; j <= len; j++) {
                    Serial.write(packet[j]);
                  }
                  Serial.println();
                } else {
                  Serial.println("CRC invalide ❌");
                }
              }
            }
          } else if (inFrame) {
            if (packetIndex < sizeof(packet)) {
              packet[packetIndex++] = currentByte;
            } else {
              inFrame = false;
              packetIndex = 0;
            }
          }

          currentByte = 0;
          bitCount = 0;
        }
      }
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// === SETUP PRINCIPAL ===
void setup() {
  Serial.begin(115200);
  pinMode(TX_PIN, OUTPUT);
  pinMode(RX_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(RX_PIN), handleRX, CHANGE);

  xTaskCreatePinnedToCore(TaskTX, "TX", 4096, NULL, 1, NULL, 1);
  xTaskCreatePinnedToCore(TaskRX, "RX", 4096, NULL, 1, NULL, 0);

  Serial.println("🛰️ Full-Duplex ESP32 Manchester Communication Initialisée !");
}

void loop() {
  // Tout est géré par FreeRTOS
}
