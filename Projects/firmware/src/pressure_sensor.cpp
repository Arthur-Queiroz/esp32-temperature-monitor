#include "pressure_sensor.h"

PressureSensorG41::PressureSensorG41(int pin) : _pin(pin) {}

void PressureSensorG41::begin() {
    // GPIO34 é input-only no ESP32; nenhuma configuração adicional necessária
}

float PressureSensorG41::readPressureKpa() {
    long soma = 0;
    for (int i = 0; i < NUM_SAMPLES; i++) {
        soma += analogRead(_pin);
        delay(2);
    }
    float tensao      = (soma / NUM_SAMPLES) * V_REF / ADC_MAX;
    float pressao_mpa = (tensao / VCC - 0.1f) / 0.75f;
    float pressao_kpa = pressao_mpa * 1000.0f;
    return pressao_kpa < 0.0f ? 0.0f : pressao_kpa;
}
