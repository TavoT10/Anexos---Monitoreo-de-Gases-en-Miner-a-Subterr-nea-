/* SENDER ESP32
   - Lee 4 sensores MQ (ADC pins 32,33,34,35)
   - Calcula voltaje real, Rs y ppm usando parámetros predefinidos
   - Envía JSON por UDP a broadcast (o IP fija)
   - Muestra resumen en LCD
*/

#include <WiFi.h>
#include <WiFiUdp.h>
#include <LiquidCrystal.h>
#include <ArduinoJson.h>

// --- WiFi / UDP ---
const char* WIFI_SSID = "Cell de Tavo";
const char* WIFI_PASS = "para que";
const uint16_t UDP_PORT = 4210;
const bool USE_BROADCAST = true;
const char* RECEIVER_IP = "192.168.1.100"; // si no usas broadcast pon la IP del receiver

WiFiUDP udp;

// --- LCD (Sender) ---
LiquidCrystal lcd(21, 22, 19, 18, 5, 17);

// --- ADC / sensor config ---
const float ADC_MAX = 4095.0f;
const float VREF = 3.3f;           // ADC reference
const float V_SUPPLY = 5.0f;       // sensor supply voltage (MQ module alimentado a 5V)
const float R_DIV_TOP = 10.0f;     // kΩ (divisor arriba)
const float R_DIV_BOT = 6.8f;      // kΩ (divisor abajo)
const float RL = 10.0f;            // kΩ, resistencia de carga del sensor (valor típico)

int pins[4] = {32, 33, 34, 35};    // ADC pins usados en el ESP32

struct MQParams { float a, b, R0; };
MQParams sensores[4] = {
  {1012.7,  -2.786, 4.4},  // CH4  (ejemplo)
  { 99.042, -1.518,27.5},  // CO
  {116.602, -2.769, 3.6},  // CO2
  { 36.737, -3.536, 3.6}   // H2S
};
const char* names[4] = {"CH4","CO","CO2","H2S"};

// --- util functions ---
void connectWiFi(){
  if (WiFi.status()==WL_CONNECTED) return;
  Serial.print("Conectando WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status()!=WL_CONNECTED && millis()-t0 < 15000) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  if (WiFi.status()==WL_CONNECTED) Serial.println("OK");
  else Serial.println("FAIL");
}

IPAddress computeBroadcast(){
  IPAddress ip = WiFi.localIP();
  IPAddress mask = WiFi.subnetMask();
  IPAddress bc;
  for(int i=0;i<4;i++) bc[i] = (ip[i] | (~mask[i] & 0xFF));
  return bc;
}

// devuelve la tensión real del sensor (en V, aproximada), invierte el divisor
float leerVreal(int pin){
  int raw = analogRead(pin);
  float vDiv = (raw / ADC_MAX) * VREF; // tensión en el nodo ADC (después del divisor)
  // invertir divisor para recuperar tensión del sensor (antes del divisor)
  float vSensor = vDiv * ( (R_DIV_TOP + R_DIV_BOT) / R_DIV_BOT );
  return vSensor; // en voltios (esperado 0..~5V)
}
float calcRs(float vSensor){
  if (vSensor < 0.01f) vSensor = 0.01f;
  return RL * (V_SUPPLY - vSensor) / vSensor; // RL en kΩ, devuelve Rs en kΩ
}
float calcPPM(float Rs, MQParams &p){
  // p.a, p.b, p.R0
  if (Rs <= 0.0f) return 0.0f;
  return p.a * pow( Rs / p.R0, p.b );
}

unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 4000;

void setup(){
  Serial.begin(115200);
  lcd.begin(16,2);
  lcd.print("Sender init...");
  delay(300);

  analogReadResolution(12);
  // recommended attenuations (ADC pins)
  for (int i=0;i<4;i++) analogSetPinAttenuation(pins[i], ADC_11db);

  connectWiFi();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("IP:");
  lcd.print(WiFi.localIP());
  lcd.setCursor(0,1);
  lcd.print("Enviando...");
  delay(500);
}

void loop(){
  connectWiFi();

  if (millis() - lastSend < SEND_INTERVAL) { delay(10); return; }
  lastSend = millis();

  float volt[4], Rs[4], ppm[4];
  for (int i=0;i<4;i++){
    volt[i] = leerVreal(pins[i]);        // tensión del sensor (V)
    Rs[i]   = calcRs(volt[i]);          // Rs en kΩ
    ppm[i]  = calcPPM(Rs[i], sensores[i]);
  }

  // Construir JSON
  StaticJsonDocument<256> doc;
  doc["from"] = WiFi.localIP().toString();
  for (int i=0;i<4;i++){
    JsonObject s = doc.createNestedObject(names[i]);
    s["ppm"] = round(ppm[i]*10.0)/10.0;       // 1 decimal
    s["V"]   = round(volt[i]*100.0)/100.0;    // 2 decimales
  }
  char out[256];
  size_t n = serializeJson(doc, out, sizeof(out));

  // destino
  IPAddress dest;
  if (USE_BROADCAST) dest = computeBroadcast();
  else dest.fromString(RECEIVER_IP);

  udp.beginPacket(dest, UDP_PORT);
  udp.write((const uint8_t*)out, n);
  udp.endPacket();

  Serial.printf("Enviado a %s -> %s\n", dest.toString().c_str(), out);

  // Mostrar resumen en LCD (2 líneas)
  lcd.clear();
  String l1 = String(names[0]) + ":" + String(ppm[0],1) + " ";
  l1 += String(names[1]) + ":" + String(ppm[1],1);
  lcd.setCursor(0,0); lcd.print(l1.substring(0,16));

  String l2 = String(names[2]) + ":" + String(ppm[2],1) + " ";
  l2 += String(names[3]) + ":" + String(ppm[3],1);
  lcd.setCursor(0,1); lcd.print(l2.substring(0,16));
}
