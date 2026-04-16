#include <Arduino.h>

// Teste isolado do botao NF no GPIO4
// Circuito: GPIO4 -> botao NF -> GND  (INPUT_PULLUP)
const int botaoPin = 4;
const int ledPin   = 2;   // LED built-in (ajuste se necessario)

const unsigned long TEMPO_SEGURAR_MS = 10000; // 10 segundos

int estadoAnterior = -1;
unsigned long inicioPressao = 0;
bool ledLigado = false;

void setup() {
  Serial.begin(115200);
  pinMode(botaoPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);
  Serial.println("=== TESTE BOTAO NF ===");
  Serial.println("Segure 10s para acender o LED.");
  Serial.print("Estado inicial: ");
  Serial.println(digitalRead(botaoPin) == LOW ? "LOW (NF fechado = repouso)" : "HIGH (NF aberto = pressionado)");
}

void loop() {
  int estado = digitalRead(botaoPin);

  if (estado != estadoAnterior) {
    Serial.print("["); Serial.print(millis()); Serial.print(" ms]  raw=");
    Serial.print(estado);
    Serial.println(estado == LOW ? "  -> NF FECHADO (repouso)" : "  -> NF ABERTO (pressionado)");

    if (estado == HIGH) {
      // botao pressionado: inicia contagem
      inicioPressao = millis();
    } else {
      // botao solto: apaga LED e reseta
      ledLigado = false;
      digitalWrite(ledPin, LOW);
      Serial.println("[LED] Apagado.");
    }

    estadoAnterior = estado;
  }

  // Verifica se atingiu 10s com botao ainda pressionado
  if (estado == HIGH && !ledLigado && (millis() - inicioPressao >= TEMPO_SEGURAR_MS)) {
    ledLigado = true;
    digitalWrite(ledPin, HIGH);
    Serial.println("[LED] Aceso! (10s segurados)");
  }
}