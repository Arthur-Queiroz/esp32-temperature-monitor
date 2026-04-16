#include <Arduino.h>

// Circuito: 3.3V -> Resistor 10k fixo -> GPIO4 -> NTC 10k -> GND
// Baseado em: Vida de Silicio - Kit ESP32 - Aula 4

int pinoNTC   = 4;       // PINO DO NTC10K
int pinoLED   = 2;       // LED EMBUTIDO NO ESP32
double Vs     = 3.3;     // TENSAO DE SAIDA DO ESP32
double R1     = 10000;   // RESISTOR UTILIZADO NO DIVISOR DE TENSAO
double Beta   = 3950;    // VALOR DE BETA
double To     = 298.15;  // VALOR EM KELVIN REFERENTE A 25 CELSIUS
double Ro     = 10000;
double adcMax = 4095.0;

int contadorAcima  = 0;  // contagem de leituras consecutivas acima de 30 graus
int contadorAbaixo = 0;  // contagem de leituras consecutivas abaixo de 30 graus

void setup() {
  Serial.begin(115200);
  pinMode(pinoLED, OUTPUT);
  digitalWrite(pinoLED, LOW);
}

void loop() {
  double Vout, Rt = 0;
  double T, Tc, adc = 0;

  adc = analogRead(pinoNTC);

  Vout = adc * Vs / adcMax;
  Rt   = R1 * Vout / (Vs - Vout);
  T    = 1 / (1 / To + log(Rt / Ro) / Beta);
  Tc   = T - 273.15;

  Serial.print("Temperatura: ");
  Serial.print(Tc);
  Serial.println(" C");

  if (Tc > 30) {
    contadorAcima++;
    contadorAbaixo = 0;
    if (contadorAcima >= 5) {
      digitalWrite(pinoLED, HIGH);
    }
  } else {
    contadorAbaixo++;
    contadorAcima = 0;
    if (contadorAbaixo >= 5) {
      digitalWrite(pinoLED, LOW);
    }
  }

  delay(2000);
}
