#ifndef TEMPERATURE_SENSOR_H
#define TEMPERATURE_SENSOR_H

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// DS18B20 — sensor digital OneWire
// Circuito: pino -> DS18B20 DATA -> resistor 4.7k pull-up para 3.3V
class TemperatureSensor {
public:
    explicit TemperatureSensor(int pin);

    void  begin();
    float readTemperature();     // retorna °C; NAN em caso de erro
    const char* getStatusMessage();

private:
    OneWire        _oneWire;
    DallasTemperature _sensors;
};

#endif
