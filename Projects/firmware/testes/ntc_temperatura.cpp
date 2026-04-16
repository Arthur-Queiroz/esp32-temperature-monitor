#include <Arduino.h>

// Circuito: 3.3V -> Resistor 10k fixo -> NTC_PIN -> NTC 10k -> GND
const int ntcPin  = 34;   // pino analogico do sensor NTC (GPIO34 no ESP32)
const int ledPin  = 2;    // LED (LED embutido no ESP32)

const float TEMP_LIMITE = 5.0f;   // acende o LED acima deste valor (graus C)

const float NTC_BETA = 3950.0f;   // coeficiente Beta do NTC 10k
const float NTC_R0   = 10000.0f;  // resistencia nominal a 25 graus C
const float NTC_T0   = 298.15f;   // 25 graus C em Kelvin
const float R_FIXO   = 10000.0f;  // resistor fixo do divisor de tensao
const int   ADC_MAX  = 4095;      // 4095 para ESP32, 1023 para Arduino Uno/Nano

float lerTemperatura() {
  const int NUM_AMOSTRAS = 10;
  long soma = 0;
  for (int i = 0; i < NUM_AMOSTRAS; i++) {
    int amostra = analogRead(ntcPin);
    Serial.print("  ADC bruto: "); Serial.println(amostra);
    if (amostra <= 0 || amostra >= ADC_MAX) return NAN;
    soma += amostra;
    delay(2);
  }
  int leitura = soma / NUM_AMOSTRAS;
  if (leitura <= 0 || leitura >= ADC_MAX) return NAN;

  float resistenciaNTC = R_FIXO * (float)leitura / (ADC_MAX - leitura);
  float tempKelvin = 1.0f / (1.0f / NTC_T0 + (1.0f / NTC_BETA) * log(resistenciaNTC / NTC_R0));
  return tempKelvin - 273.15f;
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("Sensor NTC 10k iniciado");
}

void loop() {
  float temp = lerTemperatura();

  if (isnan(temp)) {
    Serial.println("ERRO: leitura invalida! Verifique as conexoes.");
    digitalWrite(ledPin, LOW);
  } else {
    Serial.print("Temperatura: ");
    Serial.print(temp, 1);
    Serial.print(" C  |  LED: ");
    if (temp > TEMP_LIMITE) {
      digitalWrite(ledPin, HIGH);
      Serial.println("ACESO");
    } else {
      digitalWrite(ledPin, LOW);
      Serial.println("apagado");
    }
  }

  delay(1000);
}
