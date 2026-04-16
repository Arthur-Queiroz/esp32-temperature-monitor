// ============================================================
//  Teste isolado da lógica do botão
//  Botão NF (normalmente fechado) no pino 39
//  INPUT_PULLUP → não pressionado = LOW, pressionado = HIGH
// ============================================================

const int buttonPin = 39;

// Debounce
bool          lastRawButton    = HIGH;  // NF em repouso = HIGH com pullup? ajuste conforme seu circuito
unsigned long lastDebounceTime = 0;
const unsigned long DEBOUNCE_MS = 50;

// Lógica de pressão longa
bool          buttonWasPressed = false;
unsigned long pressStartTime   = 0;
int           longPressCount   = 0;
const unsigned long LONG_PRESS_MS = 5000;

void setup() {
    Serial.begin(115200);
    pinMode(buttonPin, INPUT_PULLUP);

    // Lê o estado real do pino para evitar falso disparo na inicialização
    lastRawButton = digitalRead(buttonPin);

    Serial.println("=== Teste do Botão ===");
    Serial.print("Estado inicial do pino: ");
    Serial.println(lastRawButton == HIGH ? "HIGH" : "LOW");
}

void loop() {
    unsigned long now = millis();

    bool rawButton = digitalRead(buttonPin);

    // Detecta mudança de estado → reinicia temporizador de debounce
    if (rawButton != lastRawButton) {
        lastDebounceTime = now;
        lastRawButton    = rawButton;
        Serial.print("[DEBOUNCE] Mudança detectada → ");
        Serial.println(rawButton == HIGH ? "HIGH" : "LOW");
    }

    // Só processa se o estado ficou estável por DEBOUNCE_MS
    if (now - lastDebounceTime >= DEBOUNCE_MS) {
        bool buttonState = rawButton;

        if (buttonState == HIGH && !buttonWasPressed) {
            // Borda de subida: botão pressionado
            pressStartTime   = now;
            buttonWasPressed = true;
            Serial.println("[BOTAO] Pressionado — aguardando soltura...");

        } else if (buttonState == LOW && buttonWasPressed) {
            // Borda de descida: botão solto
            unsigned long duration = now - pressStartTime;
            buttonWasPressed = false;

            Serial.print("[BOTAO] Solto após ");
            Serial.print(duration);
            Serial.println(" ms");

            if (duration >= LONG_PRESS_MS) {
                longPressCount++;
                Serial.print("[BOTAO] PRESSAO LONGA (");
                Serial.print(duration / 1000);
                Serial.print(" s) | Contagem: ");
                Serial.print(longPressCount);
                Serial.println("/3");

                if (longPressCount >= 3) {
                    longPressCount = 0;
                    Serial.println("[BOTAO] *** 3 PRESSOES LONGAS — ATIVADO! ***");
                }
            } else {
                Serial.print("[BOTAO] Pressao curta (");
                Serial.print(duration);
                Serial.println(" ms) — ignorada");
            }
        }
    }
}
