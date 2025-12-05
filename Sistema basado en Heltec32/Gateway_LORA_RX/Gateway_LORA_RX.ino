#include <Arduino.h>
#include <Wire.h>
#include "LoRaWan_APP.h"
#include "HT_SSD1306Wire.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ——— Wi-Fi & MQTT Config ———
const char* ssid            = "Cell de Tavo";
const char* password        = "para que";
const char* mqtt_broker     = "paranoid.lat";
const int   mqtt_port       = 1883;
const char* mqtt_username   = "iot.paranoid";
const char* mqtt_password   = "iot.paranoid123.E=mc2";
const char* mqtt_topic      = "gunjop/prueba/g";

WiFiClient    wifiClient;
PubSubClient  mqttClient(wifiClient);

// ——— LoRa Config ———
#define RF_FREQUENCY   915000000
#define LORA_BW        0
#define LORA_SF        7
#define LORA_CR        1
#define LORA_PREAMBLE  8
#define LORA_IQINV     false

static RadioEvents_t RadioEvents;   
bool loraIdle = true;
const uint8_t ALLOWED_SRC = 0x01;

// ——— OLED Config ———
static SSD1306Wire display(
  0x3c, 500000, SDA_OLED, SCL_OLED, GEOMETRY_128_64, RST_OLED
);
void VextON() {
  pinMode(Vext, OUTPUT);
  digitalWrite(Vext, LOW);
}
void displayReset() {
  pinMode(RST_OLED, OUTPUT);
  digitalWrite(RST_OLED, HIGH); delay(1);
  digitalWrite(RST_OLED, LOW);  delay(1);
  digitalWrite(RST_OLED, HIGH); delay(1);
}

// ——— MQTT Helpers ———
void setup_wifi() {
  Serial.printf("Conectando a %s …", ssid);
  WiFi.begin(ssid, password);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(500); Serial.print('.');
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" conectado");
  } else {
    Serial.println(" fallo");
  }
}
void reconnectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Conectando MQTT…");
    if (mqttClient.connect("ESP32_Receiver", mqtt_username, mqtt_password)) {
      Serial.println("OK");
    } else {
      Serial.print("Error rc=");
      Serial.print(mqttClient.state());
      Serial.println(" reintentando en 5s");
      delay(5000);
    }
  }
}

// ——— LoRa Callbacks ———
void OnRxDone(uint8_t *payload, uint16_t size, int16_t rssi, int8_t snr) {
  Radio.Sleep();
  loraIdle = true;
  if (size != 10) return;  
  if (payload[0] != ALLOWED_SRC) return;

  // Extraer ppm
  float ppm[4];
  int idx = 2;
  for (int i = 0; i < 4; i++) {
    uint16_t raw = payload[idx++] | (payload[idx++] << 8);
    ppm[i] = raw / 100.0;
  }

  // Serial
  Serial.printf("Rx de 0x%02X RSSI=%d  CH4=%.2f CO=%.2f CO2=%.2f H2S=%.2f\n",
                payload[0], rssi, ppm[0], ppm[1], ppm[2], ppm[3]);

  // OLED
  display.clear();
  display.setFont(ArialMT_Plain_10);
  display.drawString(0,  0, "From:0x"+String(payload[0],HEX));
  display.drawString(0, 12, "CH4: "+String(ppm[0],1)+" ppm");
  display.drawString(0, 24, "CO:  "+String(ppm[1],1)+" ppm");
  display.drawString(0, 36, "CO2: "+String(ppm[2],1)+" ppm");
  display.drawString(0, 48, "H2S: "+String(ppm[3],1)+" ppm");
  display.display();

  // Publicar JSON a MQTT
  if (WiFi.status() == WL_CONNECTED) {
    if (!mqttClient.connected()) reconnectMQTT();
    StaticJsonDocument<256> doc;
    doc["from"] = payload[0];
    doc["CH4"]  = ppm[0];
    doc["CO"]   = ppm[1];
    doc["CO2"]  = ppm[2];
    doc["H2S"]  = ppm[3];
    char buf[256];
    size_t n = serializeJson(doc, buf);
    if (mqttClient.publish(mqtt_topic, buf, n)) {
      Serial.println("Publicado en MQTT");
    } else {
      Serial.println("Error publicando MQTT");
    }
  } else {
    Serial.println("WiFi desconectado, reconectando...");
    setup_wifi();
  }
}
void OnRxTimeout() { loraIdle = true; Radio.Sleep(); }
void OnTxDone()    { loraIdle = true; Radio.Sleep(); }

void setup() {
  Serial.begin(115200);
  delay(100);
  // OLED
  Wire.begin(SDA_OLED, SCL_OLED);
  VextON(); displayReset();
  display.init();
  display.flipScreenVertically();

  // WiFi + MQTT
  setup_wifi();
  mqttClient.setServer(mqtt_broker, mqtt_port);

  // LoRa
  Mcu.begin(0,0);
  RadioEvents.RxDone      = OnRxDone;
  RadioEvents.TxTimeout   = OnRxTimeout;
  RadioEvents.TxDone      = OnTxDone;
  Radio.Init(&RadioEvents);
  Radio.SetChannel(RF_FREQUENCY);
  Radio.SetRxConfig(
    MODEM_LORA, LORA_BW, LORA_SF, LORA_CR, 0,
    LORA_PREAMBLE, 0, false, 0, true, 0, 0, LORA_IQINV, true
  );

  Serial.println("=== Receiver MQTT LoRa iniciado ===");
}

void loop() {
  if (loraIdle) {
    loraIdle = false;
    Radio.Rx(0);  // modo Rx continuo
  }
  Radio.IrqProcess();
  mqttClient.loop();
}
