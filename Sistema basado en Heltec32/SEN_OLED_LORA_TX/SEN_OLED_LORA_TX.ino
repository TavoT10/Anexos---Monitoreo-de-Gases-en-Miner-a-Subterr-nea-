#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "LoRaWan_APP.h"
#include "HT_SSD1306Wire.h"

// ——— LoRa Config ———
#define RF_FREQUENCY 915000000
#define TX_OUTPUT_POWER 5
#define LORA_BW 0
#define LORA_SF 7
#define LORA_CR 1
#define LORA_PREAMBLE 8
#define LORA_IQINV false

static RadioEvents_t RadioEvents;
bool loraIdle = true;

const uint8_t DEV_ID = 0x01, DST_ID = 0x02;

// ——— MQ Config ———
#define MQ4_PIN    3
#define MQ7_PIN    4
#define MQ135_PIN  2
#define MQ136_PIN  1
#define ADC_MAX    4095.0
#define VREF       3.3
#define R_TOP      1.777
#define R_BOT      3.250

struct MQParams { float a,b,R0; };
MQParams sensores[4] = {
  {1012.7,  -2.786, 4.4},
  { 99.042, -1.518,27.5},
  {116.602, -2.769, 3.6},
  { 36.737, -3.536, 3.6}
};
const char* names[4] = {"CH4","CO","CO2","H2S"};
int pins[4] = { MQ4_PIN, MQ7_PIN, MQ135_PIN, MQ136_PIN };

// ——— OLED ———
static SSD1306Wire display(0x3c, 500000, SDA_OLED, SCL_OLED, GEOMETRY_128_64, RST_OLED);
void VextON(){ pinMode(Vext, OUTPUT); digitalWrite(Vext, LOW); }
void displayReset(){ pinMode(RST_OLED, OUTPUT); digitalWrite(RST_OLED, HIGH); delay(1); digitalWrite(RST_OLED, LOW); delay(1); digitalWrite(RST_OLED, HIGH); delay(1); }

// ——— Funciones ———
float leerVreal(int pin){
  int raw = analogRead(pin);
  float vDiv = (raw/ADC_MAX)*VREF;
  return vDiv*(R_TOP+R_BOT)/R_BOT;
}
float calcRs(float v){ if(v<0.01) v=0.01; return R_TOP*(5.0 - v)/v; }
float calcPPM(float Rs, MQParams &p){ return p.a * pow(Rs/p.R0, p.b); }

void OnTxDone()    { loraIdle = true; Radio.Sleep(); }
void OnTxTimeout() { loraIdle = true; Radio.Sleep(); }

void setup(){
  Serial.begin(115200);
  Wire.begin(SDA_OLED, SCL_OLED);
  VextON(); displayReset(); display.init(); display.setFont(ArialMT_Plain_10);
  display.drawString(0,0,"Iniciando..."); display.display();

  Mcu.begin(0,0);
  RadioEvents.TxDone = OnTxDone;
  RadioEvents.TxTimeout = OnTxTimeout;
  Radio.Init(&RadioEvents);
  Radio.SetChannel(RF_FREQUENCY);
  Radio.SetTxConfig(MODEM_LORA, TX_OUTPUT_POWER, 0, LORA_BW, LORA_SF, LORA_CR, LORA_PREAMBLE,
                    false, true, 0,0, LORA_IQINV, 3000);

  analogReadResolution(12);
  for(int i=0;i<4;i++) analogSetPinAttenuation(pins[i], ADC_11db);

  Serial.println("=== Sender iniciado ===");
}

void loop(){
  static uint32_t last=0;
  Radio.IrqProcess();
  if(millis()-last < 10000) return;
  last = millis();

  float v[4], Rs[4], ppm[4];
  for(int i=0;i<4;i++){
    v[i]=leerVreal(pins[i]);
    Rs[i]=calcRs(v[i]);
    ppm[i]=calcPPM(Rs[i], sensores[i]);
  }

  uint8_t buf[10]; int idx=0;
  buf[idx++]=DEV_ID; buf[idx++]=DST_ID;
  for(int i=0;i<4;i++){
    uint16_t x = round(ppm[i]*100);
    buf[idx++]=lowByte(x); buf[idx++]=highByte(x);
  }

  if(loraIdle){
    loraIdle=false;
    Serial.printf("Tx to 0x%02X → CH4=%.2f CO=%.2f CO2=%.2f H2S=%.2f\n",
                  DST_ID, ppm[0], ppm[1], ppm[2], ppm[3]);
    Radio.Send(buf, idx);
  }

  display.clear();
  for(int i=0;i<4;i++)
    display.drawString(0, i*12, String(names[i])+": "+String(ppm[i],1)+" ppm");
  display.display();
}
