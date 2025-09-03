#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// === Broches ===
#define PIN_TRANSMIT 32
#define PIN_RECEIVE 26

// === Durée d'un bit Manchester (ms) ===
#define MANCHESTER_BIT_MS 4

// === Message à envoyer ===
const char* messageToTransmit = "!! Domingo est le meilleur, Domingo est le goat, vive le Mexique, viva Mexico !!";

// === Tampon de réception ===
char receptionBuffer[256];

// === Trame ===
const uint8_t TRAME_PREAMBLE = 0x55;
const uint8_t TRAME_START = 0x7E;
const uint8_t TRAME_END = 0x7E;

// === Synchronisation ===
volatile bool messageRecu = false;
volatile bool flipError = false;  // Injection d'erreur une seule fois
unsigned long chronoDebut = 0;

// === CRC16 ===
uint16_t computeCRC16(const uint8_t* buffer, size_t size) {
  uint16_t crcVal = 0xFFFF;
  for (size_t idx = 0; idx < size; idx++) {
    crcVal ^= (buffer[idx] << 8);
    for (int bit = 0; bit < 8; bit++) {
      if (crcVal & 0x8000) crcVal = (crcVal << 1) ^ 0x1021;
      else crcVal <<= 1;
    }
  }
  return crcVal;
}

// === Bit flip pour test d’erreur ===
void flipBitInBuffer(uint8_t* buffer, size_t len, int bitPos) {
  int byteIndex = bitPos / 8;
  int bitIndex = bitPos % 8;
  if (byteIndex < len) {
    buffer[byteIndex] ^= (1 << bitIndex);
  }
}

// === Manchester TX ===
void transmitManchesterBit(uint8_t bitVal) {
  if (bitVal == 0) {
    digitalWrite(PIN_TRANSMIT, HIGH);
    vTaskDelay(pdMS_TO_TICKS(MANCHESTER_BIT_MS / 2));
    digitalWrite(PIN_TRANSMIT, LOW);
    vTaskDelay(pdMS_TO_TICKS(MANCHESTER_BIT_MS / 2));
  } else {
    digitalWrite(PIN_TRANSMIT, LOW);
    vTaskDelay(pdMS_TO_TICKS(MANCHESTER_BIT_MS / 2));
    digitalWrite(PIN_TRANSMIT, HIGH);
    vTaskDelay(pdMS_TO_TICKS(MANCHESTER_BIT_MS / 2));
  }
}

void transmitManchesterByte(uint8_t octet) {
  for (int bitPos = 0; bitPos < 8; bitPos++) {
    transmitManchesterBit((octet >> bitPos) & 0x01);
  }
}

// === Manchester RX ===
uint8_t readManchesterBit() {
  int firstSample = digitalRead(PIN_RECEIVE);
  vTaskDelay(pdMS_TO_TICKS(MANCHESTER_BIT_MS / 2));
  int secondSample = digitalRead(PIN_RECEIVE);
  vTaskDelay(pdMS_TO_TICKS(MANCHESTER_BIT_MS / 2));

  if (firstSample == HIGH && secondSample == LOW) return 0;
  if (firstSample == LOW && secondSample == HIGH) return 1;

  return 0;
}

uint8_t receiveManchesterByte() {
  uint8_t octet = 0;
  for (int bitPos = 0; bitPos < 8; bitPos++) {
    octet |= (readManchesterBit() << bitPos);
  }
  return octet;
}

// === Transmission de trame ===
void sendManchesterFrame(const char* txt) {
  size_t length = strlen(txt);
  uint8_t payload[256];
  memcpy(payload, txt, length);

  uint16_t crcCalc = computeCRC16((const uint8_t*)txt, length);

  if (flipError) {
    flipBitInBuffer(payload, length, 3); // Flipper le 3e bit pour simuler erreur
    Serial.println("[TX] Erreur injectée !");
    flipError = false;
  }

  transmitManchesterByte(TRAME_PREAMBLE);
  transmitManchesterByte(TRAME_START);
  transmitManchesterByte(0x00); // type/flags
  transmitManchesterByte(length);

  for (size_t i = 0; i < length; i++) {
    transmitManchesterByte(payload[i]);
  }

  transmitManchesterByte((crcCalc >> 8) & 0xFF);
  transmitManchesterByte(crcCalc & 0xFF);
  transmitManchesterByte(TRAME_END);

  digitalWrite(PIN_TRANSMIT, HIGH);
  vTaskDelay(pdMS_TO_TICKS(8)); // silence post-trame
}

// === Réception de trame ===
bool receiveManchesterFrame(char* buffer) {
  while (true) {
    uint8_t val = receiveManchesterByte();
    if (val == TRAME_PREAMBLE) {
      val = receiveManchesterByte();
      if (val == TRAME_START) break;
    }
  }

  receiveManchesterByte(); // type/flags ignoré
  uint8_t lengthMsg = receiveManchesterByte();
  if (lengthMsg >= sizeof(receptionBuffer)) return false;

  for (int i = 0; i < lengthMsg; i++) {
    buffer[i] = receiveManchesterByte();
  }

  uint16_t crcReceived = ((uint16_t)receiveManchesterByte() << 8) | receiveManchesterByte();
  uint8_t endFlagVal = receiveManchesterByte();

  if (endFlagVal != TRAME_END) return false;

  uint16_t crcComputed = computeCRC16((const uint8_t*)buffer, lengthMsg);
  if (crcReceived != crcComputed) return false;

  buffer[lengthMsg] = '\0';
  messageRecu = true;
  return true;
}

// === Tâche transmission ===
void taskTransmit(void* params) {
  while (true) {
    messageRecu = false;
    chronoDebut = millis();

    sendManchesterFrame(messageToTransmit);

    unsigned long timeout = millis();
    while (!messageRecu && (millis() - timeout < 1000)) {
      vTaskDelay(pdMS_TO_TICKS(1));
    }

    if (messageRecu) {
      unsigned long total = millis() - chronoDebut;
      Serial.print("[COMPLET] Temps total envoi + réception : ");
      Serial.print(total);
      Serial.println(" ms");
    }

    vTaskDelay(pdMS_TO_TICKS(100)); // Pause entre les envois
  }
}

// === Tâche réception ===
void taskReceive(void* params) {
  for (;;) {
    if (receiveManchesterFrame(receptionBuffer)) {
      Serial.print("[RX] Message reçu : ");
      Serial.println(receptionBuffer);
    } else {
      Serial.println("[RX] Trame invalide ou CRC incorrect.");
    }
  }
}

// === Setup ===
void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(PIN_TRANSMIT, OUTPUT);
  pinMode(PIN_RECEIVE, INPUT_PULLUP);
  digitalWrite(PIN_TRANSMIT, HIGH);

  Serial.println("Démarrage tâches sur les 2 cœurs...");

  xTaskCreatePinnedToCore(taskTransmit, "TaskTransmit", 4096, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(taskReceive, "TaskReceive", 4096, NULL, 1, NULL, 1);
}

void loop() {
  // Rien ici
}