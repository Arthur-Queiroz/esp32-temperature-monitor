#ifndef BUTTON_CONTROLLER_H
#define BUTTON_CONTROLLER_H

#include <Arduino.h>

// Detecta pressão longa (holdMs) num botão NF com INPUT_PULLUP.
// Ao disparar, mantém o pino de saída (outPin) em HIGH por holdMs.
class ButtonController {
public:
    ButtonController(int pin, int outPin, unsigned long holdMs);

    void begin();
    void update();  // chamar no loop()

private:
    int           _pin;
    int           _outPin;
    unsigned long _holdMs;

    bool          _pressed;
    bool          _active;
    unsigned long _pressStart;
    unsigned long _activeStart;
};

#endif
