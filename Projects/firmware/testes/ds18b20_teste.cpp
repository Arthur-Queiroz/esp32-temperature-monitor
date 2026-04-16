/*
  Teste isolado — DS18B20
  Arduino IDE: instale as bibliotecas "OneWire" e "DallasTemperature"
  Altere DS18B20_PIN conforme o pino utilizado.
*/

#include <OneWire.h>
#include <DallasTemperature.h>

#define DS18B20_PIN 14  // <- mude aqui se necessario

OneWire           oneWire(DS18B20_PIN);
DallasTemperature sensors(&oneWire);

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("=== Teste DS18B20 ===");

    sensors.begin();

    int count = sensors.getDeviceCount();
    Serial.printf("Sensores encontrados: %d\n", count);

    if (count == 0) {
        Serial.println("ERRO: nenhum sensor detectado.");
        Serial.println("Verifique: fiacao, resistor pull-up 4.7k entre DATA e 3.3V, e se o sensor nao esta queimado.");
        return;
    }

    DeviceAddress addr;
    sensors.getAddress(addr, 0);
    Serial.printf("Endereco: %02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X\n",
        addr[0], addr[1], addr[2], addr[3], addr[4], addr[5], addr[6], addr[7]);
}

void loop() {
    sensors.requestTemperatures();
    float temp = sensors.getTempCByIndex(0);

    if (temp == DEVICE_DISCONNECTED_C) {
        Serial.println("ERRO: sensor desconectado.");
    } else {
        Serial.printf("Temperatura: %.1f C\n", temp);
    }

    delay(1000);
}
