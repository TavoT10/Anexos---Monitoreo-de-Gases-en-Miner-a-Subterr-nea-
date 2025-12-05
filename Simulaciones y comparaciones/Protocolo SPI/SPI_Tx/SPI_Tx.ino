#include <Wire.h>
#include "DFRobot_RGBLCD1602.h"
#include <SPI.h>

DFRobot_RGBLCD1602 lcd(0x60,16,2);
const int mq2Pin = A0;
const int colorR=255, colorG=0, colorB=0;

void setup() {
  // LCD
  lcd.init();
  lcd.setRGB(colorR,colorG,colorB);
  lcd.clear();
  // SPI
  pinMode(10, OUTPUT);      // SS como salida
  SPI.begin();              // SCK,MOSI,MISO por hardware
  SPI.setClockDivider(SPI_CLOCK_DIV8); // 2 MHz aprox
}

void loop() {
  // --- leer y escalar MQ-2 ---
  int raw = analogRead(mq2Pin);
  float voltage = raw*(5.0/1023.0);
  float ppm     = voltage*200.0;   // factor de ejemplo

  // --- mostrar en LCD ---
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("V:");
  lcd.print(voltage,2);
  lcd.print("V");
  lcd.setCursor(0,1);
  lcd.print("PPM:");
  lcd.print((int)ppm);

  // --- enviar por SPI ---
  uint16_t vInt = (uint16_t)(voltage*100);
  uint16_t pInt = (uint16_t)(ppm);
  digitalWrite(10, LOW);  // seleccionar slave
    SPI.transfer(highByte(vInt));
    SPI.transfer(lowByte (vInt));
    SPI.transfer(highByte(pInt));
    SPI.transfer(lowByte (pInt));
  digitalWrite(10, HIGH); // liberar slave

  delay(1000);
}
