// Arduino 2 – RECEPTOR (UART → LCD)

#include "DFRobot_RGBLCD1602.h"

DFRobot_RGBLCD1602 lcd(0x60, 16, 2);
const int colorR = 0, colorG = 255, colorB = 0;

String buffer = "";

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.setRGB(colorR, colorG, colorB);
  lcd.clear();
  lcd.print("Esperando...");
}

void loop() {
  // Acumula caracteres hasta fin de línea
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      // Procesar buffer "V:x.xx,PPM:yyy"
      float voltage = 0.0;
      int ppm = 0;
      int iV = buffer.indexOf("V:");
      int iP = buffer.indexOf(",PPM:");
      if (iV >= 0 && iP > iV) {
        voltage = buffer.substring(iV + 2, iP).toFloat();
        ppm     = buffer.substring(iP + 5).toInt();
      }
      buffer = "";

      // Mostrar en LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("V:");
      lcd.print(voltage, 2);
      lcd.print("V");

      lcd.setCursor(0, 1);
      lcd.print("PPM:");
      lcd.print(ppm);
    } else {
      buffer += c;
    }
  }
}
