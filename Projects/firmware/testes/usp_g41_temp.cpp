#include <Arduino.h>

// Circuito pressao: VCC (3.3V) -> sensor G41 -> GND  |  Saida analogica -> pressPin
// Circuito NTC:     3.3V -> Resistor 10k fixo -> ntcPin -> NTC 10k -> GND
// Circuito botao:   GPIO4 -> botao NF -> GND  (INPUT_PULLUP; repouso=LOW, pressionado=HIGH)
const int pressPin  = 34;  // pino analogico do sensor G41 (GPIO34 no ESP32)
const int ntcPin    = 32;  // pino analogico do NTC 10k (GPIO32 no ESP32)
const int ledPin    = 2;   // LED embutido no ESP32
const int botaoPin  = 4;   // botao de pressao longa
const int ledPin27  = 27;  // LED acionado pelo botao

const float PRESSAO_LIMITE      = 10.0f;   // kPa — acende LED acima deste valor
const unsigned long TEMPO_BOTAO = 10000UL; // ms para acionar o LED27

unsigned long inicioBotao = 0;
unsigned long inicioLed27 = 0;
bool botaoPressionado     = false;
bool led27Aceso           = false;

// --- Pressao: formula Bastelgarage ---
// Vout = VCC * (0.75 * P_mpa + 0.1)  =>  P_mpa = (Vout/VCC - 0.1) / 0.75
const float VCC     = 3.3f;   // tensao de alimentacao do sensor
const float V_REF   = 3.3f;   // tensao de referencia do ADC do ESP32
const int   ADC_MAX = 4095;   // resolucao de 12 bits do ESP32

// --- Temperatura: NTC 10k (equacao de Steinhart-Hart simplificada) ---
const float NTC_BETA = 3950.0f;   // coeficiente Beta do NTC 10k
const float NTC_R0   = 10000.0f;  // resistencia nominal a 25 graus C
const float NTC_T0   = 298.15f;   // 25 graus C em Kelvin
const float R_FIXO   = 10000.0f;  // resistor fixo do divisor de tensao

float lerPressao() {
  const int NUM_AMOSTRAS = 10;
  long soma = 0;
  for (int i = 0; i < NUM_AMOSTRAS; i++) {
    soma += analogRead(pressPin);
    delay(2);
  }
  int leitura = soma / NUM_AMOSTRAS;

  float tensao = leitura * V_REF / ADC_MAX;

  float pressao_mpa = (tensao / VCC - 0.1f) / 0.75f;
  float pressao_kpa = pressao_mpa * 1000.0f;
  if (pressao_kpa < 0.0f) return 0.0f;

  return pressao_kpa;
}

float lerTemperatura() {
  const int NUM_AMOSTRAS = 10;
  long soma = 0;
  for (int i = 0; i < NUM_AMOSTRAS; i++) {
    int amostra = analogRead(ntcPin);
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

void verificarBotao() {
  bool pressionado = (digitalRead(botaoPin) == HIGH);  // NF: abre ao pressionar -> HIGH

  if (pressionado && !botaoPressionado) {
    inicioBotao = millis();
    botaoPressionado = true;
  } else if (!pressionado) {
    botaoPressionado = false;
  }

  if (botaoPressionado && (millis() - inicioBotao >= TEMPO_BOTAO)) {
    led27Aceso = true;
    inicioLed27 = millis();
    digitalWrite(ledPin27, HIGH);
    Serial.println("Botao pressionado 10s — LED27: ACESO");
  }

  if (led27Aceso && (millis() - inicioLed27 >= TEMPO_BOTAO)) {
    led27Aceso = false;
    digitalWrite(ledPin27, LOW);
    Serial.println("LED27: APAGADO");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin,   OUTPUT);
  pinMode(ledPin27, OUTPUT);
  pinMode(botaoPin, INPUT_PULLUP);
  digitalWrite(ledPin,   LOW);
  digitalWrite(ledPin27, LOW);
  Serial.println("USP G41 + NTC 10k — formula Bastelgarage");
}

void loop() {
  verificarBotao();

  float pressao = lerPressao();
  float temp    = lerTemperatura();

  Serial.print("Pressao: ");
  Serial.print(pressao, 2);
  Serial.print(" kPa  |  Temperatura: ");
  if (isnan(temp)) {
    Serial.print("ERRO");
  } else {
    Serial.print(temp, 1);
    Serial.print(" C");
  }

  if (pressao > PRESSAO_LIMITE) {
    digitalWrite(ledPin, HIGH);
    Serial.println("  |  LED: ACESO");
  } else {
    digitalWrite(ledPin, LOW);
    Serial.println("  |  LED: apagado");
  }

  delay(1000);
}
