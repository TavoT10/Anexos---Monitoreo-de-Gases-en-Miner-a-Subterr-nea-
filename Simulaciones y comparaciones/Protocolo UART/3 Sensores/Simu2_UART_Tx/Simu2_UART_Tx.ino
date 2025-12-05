// Arduino 1 – EMISOR (3 sensores MQ → LCD + UART) - MUESTRA VOLTAJES
#include "DFRobot_RGBLCD1602.h"

// Dirección I2C del módulo (0x60 o 0x6B)
DFRobot_RGBLCD1602 lcd(0x60, 16, 2);

const int sensorPins[3] = {A0, A1, A2};   // 3 sensores
const int colorR = 255, colorG = 0, colorB = 0;

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.setRGB(colorR, colorG, colorB);
  lcd.clear();
  lcd.print("Emisor listo");
  delay(800);
}

void loop() {
  float voltage[3];
  float ppm[3];

  // Leer los 3 sensores
  for (int i = 0; i < 3; i++) {
    int raw = analogRead(sensorPins[i]);
    voltage[i] = raw * (5.0 / 1023.0);     // 0–5 V
    ppm[i]     = voltage[i] * 200.0;       // Ejemplo: 200 ppm/V (se sigue enviando)
  }

  // Mostrar voltajes en LCD (2 líneas)
  // Línea 1: V0 y V1; Línea 2: V2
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

  // Enviar por UART todos los datos
  // Formato: V0:x.xx,PPM0:yyy,V1:x.xx,PPM1:yyy,V2:x.xx,PPM2:yyy
  Serial.print("V0:");
  Serial.print(voltage[0], 2);
  Serial.print(",PPM0:");
  Serial.print((int)ppm[0]);

  Serial.print(",V1:");
  Serial.print(voltage[1], 2);
  Serial.print(",PPM1:");
  Serial.print((int)ppm[1]);

  Serial.print(",V2:");
  Serial.print(voltage[2], 2);
  Serial.print(",PPM2:");
  Serial.println((int)ppm[2]);  // termina con salto de línea

  delay(1000);
}
