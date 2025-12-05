/* RECEIVER ESP32
   - Escucha UDP en UDP_PORT
   - Parse JSON (espera que cada sensor tenga campos V y ppm)
   - Muestra SOLO V en LCD (pines: 19,18,5,17,16,4)
   - Publica el JSON recibido en MQTT
*/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <LiquidCrystal.h>

// --- WiFi / UDP ---
const char* WIFI_SSID = "Cell de Tavo";
const char* WIFI_PASS = "para que";
const uint16_t UDP_PORT = 4210;

WiFiUDP udp;

// --- MQTT ---
const char* mqtt_broker     = "paranoid.lat";
const int   mqtt_port       = 1883;
const char* mqtt_username   = "iot.paranoid";
const char* mqtt_password   = "iot.paranoid123.E=mc2";
const char* mqtt_topic      = "gunjop/prueba/g";

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

// --- LCD (Receiver) ---
LiquidCrystal lcd(19, 18, 5, 17, 16, 4); // RS, EN, D4, D5, D6, D7

void connectWiFi(){
  if (WiFi.status()==WL_CONNECTED) return;
  Serial.printf("Conectando %s ...", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status()!=WL_CONNECTED && millis()-t0 < 15000) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  if (WiFi.status()==WL_CONNECTED) {
    Serial.printf("OK IP:%s\n", WiFi.localIP().toString().c_str());
    lcd.clear();
    lcd.setCursor(0,0); lcd.print("RX IP:");
    lcd.setCursor(0,1); lcd.print(WiFi.localIP().toString().substring(0,16));
    delay(800);
  } else {
    Serial.println("WiFi FAIL");
    lcd.clear(); lcd.print("WiFi FAIL");
  }
}

void reconnectMQTT(){
  if (mqttClient.connected()) return;
  mqttClient.setServer(mqtt_broker, mqtt_port);
  String clientId = "ESP32_RX_";
  clientId += String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.print("Conectando MQTT...");
  if (mqttClient.connect(clientId.c_str(), mqtt_username, mqtt_password)) {
    Serial.println("OK");
  } else {
    Serial.printf("MQTT fail rc=%d\n", mqttClient.state());
  }
}

void setup(){
  Serial.begin(115200);
  lcd.begin(16,2);
  lcd.print("Receiver init...");
  delay(300);

  connectWiFi();

  if (!udp.begin(UDP_PORT)) {
    Serial.println("udp.begin FAILED");
    lcd.clear(); lcd.print("UDP ERROR");
  } else {
    Serial.printf("UDP bind OK port %u\n", UDP_PORT);
    lcd.clear(); lcd.print("Esperando UDP...");
  }

  mqttClient.setServer(mqtt_broker, mqtt_port);
}

void loop(){
  connectWiFi();
  if (WiFi.status() == WL_CONNECTED) {
    if (!mqttClient.connected()) reconnectMQTT();
    mqttClient.loop();
  }

  int packetSize = udp.parsePacket();
  if (packetSize <= 0) { delay(10); return; }

  static char buf[512];
  int len = udp.read(buf, sizeof(buf)-1);
  if (len <= 0) { Serial.println("udp.read <=0"); return; }
  buf[len] = '\0';
  String payload = String(buf);

  Serial.printf("UDP recvd: %s\n", payload.c_str());

  StaticJsonDocument<512> doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Serial.print("JSON parse error: "); Serial.println(err.c_str());
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print(payload.substring(0,16));
    lcd.setCursor(0,1);
    lcd.print("JSON ERR");
    return;
  }

  // Mostrar SOLO VOLTAJES en LCD (CH4,CO en línea1 ; CO2,H2S en línea2)
  const char* names[4] = {"CH4","CO","CO2","H2S"};
  String line1 = "";
  String line2 = "";

  for (int i=0;i<2;i++){
    if (doc.containsKey(names[i])) {
      float v = doc[names[i]]["V"] | 0.0;
      if (i==0) line1 += String(names[i]) + ":" + String(v,2) + "V";
      else { line1 += " "; line1 += String(names[i]) + ":" + String(v,2) + "V"; }
    }
  }
  for (int i=2;i<4;i++){
    if (doc.containsKey(names[i])) {
      float v = doc[names[i]]["V"] | 0.0;
      if (line2.length()>0) line2 += " ";
      line2 += String(names[i]) + ":" + String(v,2) + "V";
    }
  }

  // Ajustar a 16 caracteres por línea
  lcd.clear();
  lcd.setCursor(0,0); lcd.print(line1.substring(0, min( (size_t)16, line1.length())));
  lcd.setCursor(0,1); lcd.print(line2.substring(0, min( (size_t)16, line2.length())));

  // Publicar JSON en MQTT (el payload completo)
  if (WiFi.status() == WL_CONNECTED && mqttClient.connected()) {
    bool ok = mqttClient.publish(mqtt_topic, payload.c_str());
    Serial.printf("MQTT publish OK=%d topic=%s\n", ok, mqtt_topic);
  } else {
    Serial.println("No MQTT/WiFi - no publicado");
  }

  // Enviar ACK al sender
  IPAddress remoteIp = udp.remoteIP();
  uint16_t remotePort = udp.remotePort();
  udp.beginPacket(remoteIp, remotePort);
  udp.print("ACK");
  udp.endPacket();

  delay(10);
}
