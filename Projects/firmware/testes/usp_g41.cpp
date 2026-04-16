#include <Arduino.h>

// Circuito: VCC (3.3V) -> sensor G41 -> GND  |  Saida analogica -> pressPin
const int pressPin = 34;  // pino analogico do sensor G41 (GPIO34 no ESP32)
const int ledPin   = 2;   // LED embutido no ESP32

const float PRESSAO_LIMITE = 10.0f;  // kPa — acende LED acima deste valor

// Calibracao: ajuste conforme o datasheet do seu sensor
// Tensao minima e maxima de saida do sensor (em volts)
// Sensor especificado para 5V (0.5V-4.5V), alimentado com 3.3V -> escala por 3.3/5
const float V_MIN  = 0.28f;   // tensao na pressao minima (ajustado para offset do ADC do ESP32)
const float V_MAX  = 2.97f;   // tensao na pressao maxima (4.5 * 3.3/5)
// Faixa de pressao correspondente (em kPa)
const float P_MIN  = 0.0f;    // pressao na tensao minima
const float P_MAX  = 100.0f;  // pressao na tensao maxima
const float V_REF  = 3.3f;    // tensao de referencia do ADC do ESP32
const int   ADC_MAX = 4095;   // resolucao de 12 bits do ESP32

float lerPressao() {
  const int NUM_AMOSTRAS = 10;
  long soma = 0;
  for (int i = 0; i < NUM_AMOSTRAS; i++) {
    soma += analogRead(pressPin);
    delay(2);
  }
  int leitura = soma / NUM_AMOSTRAS;

  float tensao = leitura * V_REF / ADC_MAX;

  if (tensao < V_MIN) return 0.0f;
  if (tensao > V_MAX) return P_MAX;

  return (tensao - V_MIN) / (V_MAX - V_MIN) * (P_MAX - P_MIN) + P_MIN;
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("Sensor de pressao USP G41 iniciado");
}

void loop() {
  float pressao = lerPressao();

  Serial.print("Pressao: ");
  Serial.print(pressao, 2);
  Serial.print(" kPa | LED: ");

  if (pressao > PRESSAO_LIMITE) {
    digitalWrite(ledPin, HIGH);
    Serial.println("ACESO (pressao alta)");
  } else {
    digitalWrite(ledPin, LOW);
    Serial.println("apagado");
  }

  delay(1000);
}
