#include <Arduino.h>

const int buttonPin = 4;
const int ledPin    = 2;

const unsigned long TEMPO_MAX_PRESSAO = 5000;   // 5 segundos
const unsigned long JANELA_RESET      = 10000;  // 10 segundos sem pressionar reseta
const int MAX_VIOLACOES = 3;

int violacoes = 0;
bool botaoPressionado = false;
unsigned long inicioPressao  = 0;
unsigned long ultimaPressao  = 0;
bool alertaAtivo = false;
bool avisou5s    = false;  // evita spam no serial enquanto segura

void setup() {
  Serial.begin(115200);
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);
  Serial.println("Sistema iniciado.");
  Serial.println("Regra: nao segurar o botao por mais de 5s, 3 vezes seguidas.");
}

void loop() {
  unsigned long now = millis();
  bool leitura = digitalRead(buttonPin) == LOW;

  // --- Botao acabou de ser pressionado ---
  if (leitura && !botaoPressionado) {
    botaoPressionado = true;
    inicioPressao = now;
    ultimaPressao = now;
    avisou5s = false;
    Serial.println("Botao pressionado.");
  }

  // --- Aviso enquanto segura alem de 5s ---
  if (botaoPressionado && !avisou5s && (now - inicioPressao >= TEMPO_MAX_PRESSAO)) {
    avisou5s = true;
    Serial.println("ATENCAO: passou de 5 segundos segurando!");
  }

  // --- Botao foi solto ---
  if (!leitura && botaoPressionado) {
    botaoPressionado = false;
    unsigned long duracao = now - inicioPressao;
    ultimaPressao = now;

    Serial.print("Solto apos ");
    Serial.print(duracao / 1000.0f, 1);
    Serial.print("s | Violacoes: ");

    if (duracao > TEMPO_MAX_PRESSAO) {
      violacoes++;
      Serial.print(violacoes);
      Serial.println(" (+1 violacao)");

      if (violacoes >= MAX_VIOLACOES) {
        alertaAtivo = true;
        Serial.println(">>> ALERTA: 3 violacoes consecutivas! <<<");
      }
    } else {
      Serial.println(violacoes);
    }
  }

  // --- Reset apos 10s sem pressionar ---
  if (!botaoPressionado && ultimaPressao > 0 && (now - ultimaPressao >= JANELA_RESET)) {
    if (violacoes > 0 || alertaAtivo) {
      violacoes = 0;
      alertaAtivo = false;
      ultimaPressao = 0;
      Serial.println("Contagem resetada (10s sem pressionar).");
    }
  }

  digitalWrite(ledPin, alertaAtivo ? HIGH : LOW);
}
