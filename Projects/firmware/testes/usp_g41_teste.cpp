#include <Arduino.h>

// Circuito: VCC (3.3V) -> sensor G41 -> GND  |  Saida analogica -> pressPin
const int pressPin = 34;  // pino analogico do sensor G41 (GPIO34 no ESP32)
const int ledPin   = 2;   // LED embutido no ESP32

const float PRESSAO_LIMITE = 10.0f;  // kPa — acende LED acima deste valor

// Formula Bastelgarage: Vout = VCC * (0.75 * P_mpa + 0.1)
// Isolando P: P_mpa = (Vout/VCC - 0.1) / 0.75
// Sensor especificado para 5V, alimentado com 3.3V -> VCC = 3.3V
const float VCC     = 3.3f;   // tensao de alimentacao do sensor
const float V_REF   = 3.3f;   // tensao de referencia do ADC do ESP32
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

  // Formula Bastelgarage: P(MPa) = (Vout/VCC - 0.1) / 0.75
  float pressao_mpa = (tensao / VCC - 0.1f) / 0.75f;

  // Converte MPa -> kPa e limita a zero
  float pressao_kpa = pressao_mpa * 1000.0f;
  if (pressao_kpa < 0.0f) return 0.0f;

  return pressao_kpa;
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("Sensor USP G41 — formula Bastelgarage (Vout = VCC*(0.75*P+0.1))");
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
