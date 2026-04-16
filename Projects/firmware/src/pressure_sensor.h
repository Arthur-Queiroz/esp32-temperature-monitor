#ifndef PRESSURE_SENSOR_H
#define PRESSURE_SENSOR_H

#include <Arduino.h>

// Sensor G41 — fórmula Bastelgarage:
//   Vout = VCC * (0.75 * P_mpa + 0.1)
//   => P_mpa = (Vout/VCC - 0.1) / 0.75
class PressureSensorG41 {
public:
    explicit PressureSensorG41(int pin);

    void  begin();
    float readPressureKpa();  // retorna pressão em kPa (>= 0)

private:
    int _pin;

    static constexpr float VCC         = 3.3f;
    static constexpr float V_REF       = 3.3f;
    static constexpr int   ADC_MAX     = 4095;
    static constexpr int   NUM_SAMPLES = 10;
};

#endif
