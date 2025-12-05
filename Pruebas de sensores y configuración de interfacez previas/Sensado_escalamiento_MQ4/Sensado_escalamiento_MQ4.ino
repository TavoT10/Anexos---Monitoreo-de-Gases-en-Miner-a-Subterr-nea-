const int MQ4_PIN = 34;

// Divisor resistivo
const float R1 = 3250.0; // Entre AOUT y ADC
const float R2 = 9800.0; // Entre ADC y GND

// Parámetros del sensor
const float Vcc = 5.0;       // Voltaje de alimentación del sensor
const float RL = 20000.0;    // Resistencia de carga (20kΩ típica del módulo)
const float Ro = 44000.0;    // Rs en aire limpio calibrado (~44kΩ)

// Curva ajustada a MQ-4 para CH4 (del datasheet)
const float curve_a = -2.361;
const float curve_b = 2.221;

void setup() {
  Serial.begin(9600);
  analogReadResolution(12);          // 0–4095
  analogSetAttenuation(ADC_11db);    // Para rango 0–3.3V
}

void loop() {
  int rawADC = analogRead(MQ4_PIN);
  float vADC = (rawADC / 4095.0) * 3.3;

  // Escalar a voltaje real antes del divisor
  float vSensor = vADC * ((R1 + R2) / R2);

  // Calcular resistencia del sensor (Rs)
  float Rs = RL * ((Vcc - vSensor) / vSensor);

  // Calcular Rs/Ro
  float ratio = Rs / Ro;

  // Calcular ppm estimado usando curva log-log
  float ppm = pow(10, (curve_a * log10(ratio) + curve_b));

  // Limitar al rango útil del sensor (hasta 10,000 ppm)
  if (ppm > 10000) {
    ppm = 10000;
  }

  // Mostrar resultados
  Serial.println("----------");
  Serial.print("ADC: "); Serial.print(rawADC);
  Serial.print(" | V_ADC: "); Serial.print(vADC, 3); Serial.print(" V");
  Serial.print(" | V_SENSOR: "); Serial.print(vSensor, 3); Serial.println(" V");

  Serial.print("Rs: "); Serial.print(Rs, 1); Serial.print(" Ω");
  Serial.print(" | Rs/Ro: "); Serial.println(ratio, 2);

  Serial.print("CH4 estimado: "); Serial.print(ppm, 1); Serial.println(" ppm");

  delay(1000);
}
