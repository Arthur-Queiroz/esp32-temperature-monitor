#include <Arduino.h>

// Modulo IR obstáculo: OUT -> GPIO36 | VCC -> 3.3V | GND -> GND

const int pinoIR  = 36;  // saida do modulo IR (GPIO36 - input only)
const int pinoLED = 25;   // porta escolhida para o led

void setup() {
  Serial.begin(115200);
  pinMode(pinoIR,  INPUT);
  pinMode(pinoLED, OUTPUT);
  digitalWrite(pinoLED, LOW);
  Serial.println("Sensor IR iniciado");
}

void loop() {
  int leitura = digitalRead(pinoIR);

  if (leitura == LOW) {
    digitalWrite(pinoLED, HIGH);
    Serial.println("Obstaculo detectado! | LED: ACESO");
  } else {
    digitalWrite(pinoLED, LOW);
    Serial.println("Livre | LED: apagado");
  }

  delay(200);
}
