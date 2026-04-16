#include <Arduino.h>

// YF-S201: ~450 pulsos por litro (7.5 pulsos por segundo por L/min)
const int flowPin   = 14;  // pino do sinal do sensor
const int ledPin    = 2;   // LED de alerta
const int buttonPin = 4;   // botão de acionamento

volatile unsigned long pulseCount = 0;
unsigned long lastCalc = 0;
float totalLitros = 0.0f;

void IRAM_ATTR onPulse() {
  pulseCount++;
}

void setup() {
  Serial.begin(115200);
  pinMode(flowPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(flowPin), onPulse, FALLING);
  Serial.println("Sistema iniciado. Pressione o botao para verificar vazao.");
}

void loop() {
  unsigned long now = millis();

  if (now - lastCalc >= 1000) {
    lastCalc = now;

    detachInterrupt(digitalPinToInterrupt(flowPin));
    unsigned long pulsos = pulseCount;
    pulseCount = 0;
    attachInterrupt(digitalPinToInterrupt(flowPin), onPulse, FALLING);

    float flowRate = pulsos / 7.5f;          // L/min
    float litrosSegundo = flowRate / 60.0f;
    totalLitros += litrosSegundo;

    bool botaoPressionado = digitalRead(buttonPin) == LOW;

    if (botaoPressionado) {
      if (flowRate >= 20.0f) {
        digitalWrite(ledPin, LOW);
        Serial.print("[OK] Vazao suficiente: ");
      } else {
        digitalWrite(ledPin, HIGH);
        Serial.print("[ALERTA] Vazao insuficiente: ");
      }
    } else {
      digitalWrite(ledPin, LOW);
      Serial.print("Vazao: ");
    }

    Serial.print(flowRate, 2);
    Serial.print(" L/min | Total: ");
    Serial.print(totalLitros, 3);
    Serial.println(" L");
  }
}
