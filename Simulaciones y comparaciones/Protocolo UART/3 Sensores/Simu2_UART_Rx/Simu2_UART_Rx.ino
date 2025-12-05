// Arduino 2 – RECEPTOR (UART → LCD con 3 sensores) - MUESTRA VOLTAJES
#include "DFRobot_RGBLCD1602.h"

DFRobot_RGBLCD1602 lcd(0x60, 16, 2);
const int colorR = 0, colorG = 255, colorB = 0;

String buffer = "";

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.setRGB(colorR, colorG, colorB);
  lcd.clear();
  lcd.print("Receptor listo");
  delay(800);
}

void loop() {
  // Acumula caracteres hasta encontrar '\n'
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue; // ignorar CR si lo hay
    if (c == '\n') {
      // Procesar buffer completo -> extraer V0, V1, V2
      float voltage[3] = {0.0, 0.0, 0.0};

      for (int i = 0; i < 3; i++) {
        String tagV = "V" + String(i) + ":";
        String tagP = ",PPM" + String(i) + ":"; // localizador del final del voltaje

        int iV = buffer.indexOf(tagV);
        int iP = buffer.indexOf(tagP, iV); // buscar ",PPM{i}:" después de iV

        if (iV >= 0) {
          if (iP > iV) {
            // caso normal: "Vx:valor,PPMx:..."
            voltage[i] = buffer.substring(iV + tagV.length(), iP).toFloat();
          } else {
            // en caso raro (no encontró PPM para ese sensor), buscar siguiente coma o fin
            int nextComma = buffer.indexOf(',', iV + tagV.length());
            if (nextComma == -1) nextComma = buffer.length();
            voltage[i] = buffer.substring(iV + tagV.length(), nextComma).toFloat();
          }
        }
      }

      buffer = ""; // limpiar para siguiente mensaje

      // Mostrar voltajes en LCD (Línea1: V0 V1, Línea2: V2)
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("V0:");
      lcd.print(voltage[0], 2);
      lcd.print(" V1:");
      lcd.print(voltage[1], 2);

      lcd.setCursor(0, 1);
      lcd.print("V2:");
      lcd.print(voltage[2], 2);
      lcd.print(" V");
    } else {
      buffer += c; // seguir acumulando
      // prevención: si buffer crece demasiado, recortar (evitar overflow accidental)
      if (buffer.length() > 200) buffer = buffer.substring(buffer.length() - 200);
    }
  }
}
