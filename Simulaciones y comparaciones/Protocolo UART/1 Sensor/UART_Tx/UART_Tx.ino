// Arduino 1 – EMISOR (MQ-2 → LCD + UART)

#include "DFRobot_RGBLCD1602.h"

// Dirección I2C del módulo (revisa tu versión: 0x60 o 0x6B)
DFRobot_RGBLCD1602 lcd(0x60, 16, 2);

const int mq2Pin = A0;
const int colorR = 255, colorG = 0, colorB = 0;

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.setRGB(colorR, colorG, colorB);
  lcd.clear();
}

void loop() {
  // 1) Lectura y conversión
  int raw = analogRead(mq2Pin);
  float voltage = raw * (5.0 / 1023.0);     // 0–5 V
  float ppm     = voltage * 200.0;          // ejemplo: 200 ppm por V

  // 2) Mostrar en LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("V:");
  lcd.print(voltage, 2);
  lcd.print("V");

  lcd.setCursor(0, 1);
  lcd.print("PPM:");
  lcd.print(ppm, 0);

  // 3) Enviar por UART en formato identificable
  //    ejemplo: V:1.23,PPM:246
  Serial.print("V:");
  Serial.print(voltage, 2);
  Serial.print(",PPM:");
  Serial.println((int)ppm);

  delay(1000);
}
