#include <Arduino.h>
#include <NTC_Thermistor.h>

// Circuito: 3.3V -> Resistor 10k fixo -> GPIO4 -> NTC 10k -> GND

//                pino  R_fixo  R_nominal  T_nominal  Beta
NTC_Thermistor thermistor(4,   10000,  10000,     25,        3950);

void setup() {
  Serial.begin(115200);
  Serial.println("Sensor NTC 10k iniciado");
}

void loop() {
  double Tc = thermistor.readCelsius();

  Serial.print("Temperatura: ");
  Serial.print(Tc);
  Serial.println(" C");

  delay(2000);
}
