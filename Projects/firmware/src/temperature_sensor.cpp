#include "temperature_sensor.h"

TemperatureSensor::TemperatureSensor(int pin)
    : _oneWire(pin), _sensors(&_oneWire) {}

void TemperatureSensor::begin() {
    _sensors.begin();
}

float TemperatureSensor::readTemperature() {
    _sensors.requestTemperatures();
    float temp = _sensors.getTempCByIndex(0);
    if (temp == DEVICE_DISCONNECTED_C) return NAN;
    return temp;
}

const char* TemperatureSensor::getStatusMessage() {
    return "Sensor DS18B20 desconectado ou nao encontrado";
}
