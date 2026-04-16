#include "button_controller.h"

ButtonController::ButtonController(int pin, int outPin, unsigned long holdMs)
    : _pin(pin), _outPin(outPin), _holdMs(holdMs),
      _pressed(false), _active(false), _pressStart(0), _activeStart(0) {}

void ButtonController::begin() {
    pinMode(_pin,    INPUT_PULLUP);
    pinMode(_outPin, OUTPUT);
    digitalWrite(_outPin, LOW);
}

void ButtonController::update() {
    bool pressionado = (digitalRead(_pin) == HIGH);  // NF: abre ao pressionar -> HIGH

    if (pressionado && !_pressed) {
        _pressStart = millis();
        _pressed    = true;
    } else if (!pressionado) {
        _pressed = false;
    }

    if (_pressed && !_active && (millis() - _pressStart >= _holdMs)) {
        _active      = true;
        _activeStart = millis();
        digitalWrite(_outPin, HIGH);
        Serial.println("Botao pressionado 10s — LED27: ACESO");
    }

    if (_active && (millis() - _activeStart >= _holdMs)) {
        _active = false;
        digitalWrite(_outPin, LOW);
        Serial.println("LED27: APAGADO");
    }
}
