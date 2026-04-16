// ============================================================
//  Monolito para Arduino IDE
//  Gerado a partir do projeto PlatformIO learning_esp32
//
//  Nenhuma biblioteca externa necessária.
//  Sensor de temperatura: NTC 10k
//  Circuito: 3.3V ── 10kΩ ── pino analógico ── NTC ── GND
// ============================================================

#include <math.h>

// ──────────────────────────────────────────────────────────────
//  TemperatureSensor (NTC 10k via analogRead)
// ──────────────────────────────────────────────────────────────
class TemperatureSensor {
public:
    TemperatureSensor(int pin) : _pin(pin) {}

    void begin() {
        analogReadResolution(12); // 12 bits (0-4095) no ESP32
    }

    float readTemperature() {
        int adc = analogRead(_pin);
        if (adc <= 0 || adc >= 4095) return NAN;
        float r_ntc = 10000.0f * (float)adc / (float)(4095 - adc);
        float tempK = 1.0f / (1.0f / 298.15f + logf(r_ntc / 10000.0f) / 3950.0f);
        return tempK - 273.15f;
    }

    const char* getStatusMessage() {
        return "Leitura invalida (ADC na borda)";
    }

private:
    int _pin;
};

// ──────────────────────────────────────────────────────────────
//  FlowSensor  (YF-S201: ~7.5 pulsos por segundo por L/min)
// ──────────────────────────────────────────────────────────────

// Global necessário para o ISR (IRAM_ATTR não acessa membros estáticos
// de forma confiável no Arduino IDE para ESP32)
volatile unsigned long _flowPulseCount = 0;

void IRAM_ATTR flowISR() {
    _flowPulseCount++;
}

class FlowSensor {
public:
    FlowSensor(int pin)
        : _pin(pin), _lastCalc(0), _flowRate(0.0f), _totalLitros(0.0f) {}

    void begin() {
        pinMode(_pin, INPUT_PULLUP);
        attachInterrupt(digitalPinToInterrupt(_pin), flowISR, FALLING);
    }

    // Retorna true quando um novo cálculo ficou pronto (a cada 1 s)
    bool update() {
        unsigned long now = millis();
        if (now - _lastCalc < 1000) return false;
        _lastCalc = now;

        detachInterrupt(digitalPinToInterrupt(_pin));
        unsigned long pulsos = _flowPulseCount;
        _flowPulseCount = 0;
        attachInterrupt(digitalPinToInterrupt(_pin), flowISR, FALLING);

        _flowRate     = pulsos / 7.5f;
        _totalLitros += _flowRate / 60.0f;
        return true;
    }

    float getFlowRate()    const { return _flowRate; }
    float getTotalLitros() const { return _totalLitros; }

private:
    int _pin;
    unsigned long _lastCalc;
    float _flowRate;
    float _totalLitros;
};

// ──────────────────────────────────────────────────────────────
//  Pinos
// ──────────────────────────────────────────────────────────────
const int ledPin       = 26;  // LED controlado pelo botão - amarelo
const int buttonPin    = 39;  // Botão do gelo
const int flowPin      = 35;  // YF-S201
const int dhtPin       = 32;  // NTC 10k
const int tempLedPin   = 13;  // LED de alerta de temperatura - vermelho
const int flowAlertPin = 14;  // LED de alerta de vazão - verde
                              // azul - porta 33
                              // porta 36 gás

// Limites
const float TEMP_THRESHOLD = 8.0f;   // °C  — acima disso o LED vermelho acende
const float FLOW_THRESHOLD = 20.0f;  // L/min — acima disso o LED verde acende

// Sensores
TemperatureSensor tempSensor(dhtPin);
FlowSensor        flowSensor(flowPin);

// ── Estado do botão — 3 pressões longas (> 5 s) acendem o LED permanentemente
bool buttonWasPressed         = false;
unsigned long pressStartTime  = 0;
int longPressCount            = 0;
bool ledActive                = false;
const unsigned long LONG_PRESS_MS = 5000;

// Debounce
bool lastRawButton              = LOW;
unsigned long lastDebounceTime  = 0;
const unsigned long DEBOUNCE_MS = 50;

// ── Temperatura ───────────────────────────────────────────────
unsigned long lastTempRead = 0;
const unsigned long TEMP_INTERVAL = 2000;

// ── Vazão — apaga o LED só após N leituras consecutivas abaixo do limiar ──
bool flowAlertActive        = false;
int  flowBelowThreshCount   = 0;
const int FLOW_OFF_READINGS = 5;

// ──────────────────────────────────────────────────────────────
//  setup / loop
// ──────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);

    pinMode(ledPin,       OUTPUT);
    pinMode(tempLedPin,   OUTPUT);
    pinMode(flowAlertPin, OUTPUT);
    pinMode(buttonPin,    INPUT_PULLUP);

    tempSensor.begin();
    flowSensor.begin();

    Serial.println("Sistema iniciado.");
}

void loop() {
    unsigned long now = millis();

    // ── Botão — detecta 3 pressões longas (> 5 s) ────────────────────────
    bool rawButton = digitalRead(buttonPin);
    if (rawButton != lastRawButton) {
        lastDebounceTime = now;
        lastRawButton    = rawButton;
    }

    if (now - lastDebounceTime >= DEBOUNCE_MS) {
        bool buttonState = rawButton;

        if (buttonState == HIGH && !buttonWasPressed) {
            pressStartTime   = now;
            buttonWasPressed = true;
        } else if (buttonState == LOW && buttonWasPressed) {
            unsigned long duration = now - pressStartTime;
            buttonWasPressed = false;

            if (duration >= LONG_PRESS_MS) {
                longPressCount++;
                Serial.print("[BOTAO] Pressao longa: ");
                Serial.print(duration / 1000);
                Serial.print(" s | Contagem: ");
                Serial.println(longPressCount);

                if (longPressCount >= 3) {
                    ledActive      = true;
                    longPressCount = 0;
                    Serial.println("[BOTAO] 3 pressoes longas detectadas - LED ACESO");
                }
            } else {
                Serial.print("[BOTAO] Pressao curta (");
                Serial.print(duration);
                Serial.println(" ms) - ignorada");
            }
        }
    } // fim debounce

    digitalWrite(ledPin, ledActive ? HIGH : LOW);

    // ── Temperatura (a cada 2 s) ─────────────────────────────
    if (now - lastTempRead >= TEMP_INTERVAL) {
        lastTempRead = now;
        float temp = tempSensor.readTemperature();
        if (!isnan(temp)) {
            bool alerta = temp > TEMP_THRESHOLD;
            digitalWrite(tempLedPin, alerta ? HIGH : LOW);
            Serial.print("[TEMP] ");
            Serial.print(temp, 1);
            Serial.print(" C");
            Serial.println(alerta ? " -> LED ACESO" : " -> LED apagado");
        } else {
            Serial.println("[TEMP] ERRO: " + String(tempSensor.getStatusMessage()));
        }
    }

    // ── Vazão (a cada 1 s) ───────────────────────────────────
    if (flowSensor.update()) {
        float flowRate = flowSensor.getFlowRate();

        if (flowRate > FLOW_THRESHOLD) {
            flowAlertActive      = true;
            flowBelowThreshCount = 0;
        } else if (flowAlertActive) {
            flowBelowThreshCount++;
            if (flowBelowThreshCount >= FLOW_OFF_READINGS) {
                flowAlertActive      = false;
                flowBelowThreshCount = 0;
            }
        }

        digitalWrite(flowAlertPin, flowAlertActive ? HIGH : LOW);

        Serial.print(flowAlertActive ? "[VAZAO] ALERTA - " : "[VAZAO] OK - ");
        Serial.print(flowRate, 2);
        Serial.print(" L/min | Total: ");
        Serial.print(flowSensor.getTotalLitros(), 3);
        Serial.println(" L");
    }
}
