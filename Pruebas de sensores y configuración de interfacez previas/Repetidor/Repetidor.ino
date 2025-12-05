#include <SPI.h>
#include <LoRa.h>

// IDs
const uint8_t DEV_ID = 0x02;   // Este nodo repetidor
const uint8_t DST_ID = 0x03;   // Destino final (receiver)
#define MAX_SALTOS 3

// Pines del SX1276 en tu ESP32
#define PIN_NSS   5
#define PIN_RST   14
#define PIN_DIO0  26
#define PIN_SCK   18
#define PIN_MISO  19
#define PIN_MOSI  23

void setup() {
  Serial.begin(115200);
  while(!Serial);

  // Inicializa el bus SPI y LoRa
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_NSS);
  LoRa.setPins(PIN_NSS, PIN_RST, PIN_DIO0);
  if (!LoRa.begin(915E6)) {
    Serial.println("Error al iniciar LoRa");
    while (1);
  }
  Serial.println("=== Repetidor LoRa iniciado ===");
}

void loop() {
  // Espera paquete entrante
  int packetSize = LoRa.parsePacket();
  if (packetSize > 0) {
    // Extrae cabecera
    uint8_t sender   = LoRa.read();  // quien lo envió originalmente
    uint8_t receiver = LoRa.read();  // a quien iba dirigido
    uint8_t saltos   = LoRa.read();  // contador de saltos

    // Lee el resto como payload
    String payload = "";
    while (LoRa.available()) {
      payload += (char)LoRa.read();
    }

    Serial.printf("Rx de 0x%02X → 0x%02X (saltos %d): %s\n",
                  sender, receiver, saltos, payload.c_str());

    // Si no era para mí (DEV_ID) y no supera MAX_SALTOS, lo reenvío
    if (receiver != DEV_ID && saltos < MAX_SALTOS) {
      Serial.println("Reenviando paquete...");

      LoRa.beginPacket();
      // Reempaqueto exactamente los mismos sender/receiver, solo incremento saltos
      LoRa.write(sender);
      LoRa.write(receiver);
      LoRa.write(saltos + 1);
      LoRa.print(payload);
      LoRa.endPacket();
    }
  }
}
