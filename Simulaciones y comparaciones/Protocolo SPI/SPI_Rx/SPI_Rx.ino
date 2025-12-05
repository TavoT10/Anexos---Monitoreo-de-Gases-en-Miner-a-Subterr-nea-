#include <Wire.h>
#include "DFRobot_RGBLCD1602.h"
#include <SPI.h>

DFRobot_RGBLCD1602 lcd(0x60,16,2);
const int colorR=0, colorG=255, colorB=0;

volatile uint8_t buf[4];
volatile uint8_t indexBuf = 0;
volatile bool ready = false;

ISR (SPI_STC_vect) {
  // Se ejecuta al completar cada byte
  buf[indexBuf++] = SPDR;  
  if (indexBuf >= 4) {
    indexBuf = 0;
    ready = true;
  }
}

void setup() {
  // LCD
  lcd.init();
  lcd.setRGB(colorR,colorG,colorB);
  lcd.clear();
  lcd.print("Esperando SPI");
  // SPI en modo esclavo
  pinMode(MISO, OUTPUT);
  SPCR |= _BV(SPE);        // habilita SPI en modo slave
  SPI.attachInterrupt();   // habilita ISR SPI_STC_vect
}

void loop() {
  if (ready) {
    ready = false;
    // Reconstruir valores
    uint16_t vInt = (buf[0]<<8) | buf[1];
    uint16_t pInt = (buf[2]<<8) | buf[3];
    float voltage = vInt / 100.0;
    int ppm = pInt;

    // Mostrar en LCD
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("V:");
    lcd.print(voltage,2);
    lcd.print("V");
    lcd.setCursor(0,1);
    lcd.print("PPM:");
    lcd.print(ppm);
  }
}
