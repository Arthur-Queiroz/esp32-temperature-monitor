#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WebSocketsServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include "wifi_config.h"
#include "pressure_sensor.h"
#include "temperature_sensor.h"
#include "button_controller.h"

// ── Pinos ─────────────────────────────────────────────────────────────────────
const int pressPin = 36;
const int ntcPin   = 14;
const int ledPin   = 2;
const int botaoPin = 4;
const int ledPin27 = 27;

// ── Limites ───────────────────────────────────────────────────────────────────
const float         PRESSAO_LIMITE = 10.0f;
const unsigned long TEMPO_BOTAO    = 10000UL;

// ── Objetos ───────────────────────────────────────────────────────────────────
PressureSensorG41  pressureSensor(pressPin);
TemperatureSensor  tempSensor(ntcPin);
ButtonController   button(botaoPin, ledPin27, TEMPO_BOTAO);
WebSocketsServer   wsServer(WS_PORT);

// ── Estado ────────────────────────────────────────────────────────────────────
bool wifiReady = false;

unsigned long lastSensorRead = 0;
unsigned long lastHttpPost   = 0;
const unsigned long SENSOR_INTERVAL = 1000;
const unsigned long HTTP_INTERVAL   = 30000;

// ── Forward declarations ───────────────────────────────────────────────────────
void onWebSocketEvent(uint8_t client, WStype_t type, uint8_t* payload, size_t length);

// ── Provisionamento serial ─────────────────────────────────────────────────────
static String serialBuf;   // acumula caracteres até '\n'

bool loadWifiCredentials(String &ssid, String &pass) {
    Preferences p;
    p.begin("wifi-cfg", true);
    ssid = p.getString("ssid", "");
    pass = p.getString("pass", "");
    p.end();
    return ssid.length() > 0;
}

void saveWifiCredentials(const String &ssid, const String &pass) {
    Preferences p;
    p.begin("wifi-cfg", false);
    p.putString("ssid", ssid);
    p.putString("pass", pass);
    p.end();
}

bool tryConnectWifi(const String &ssid, const String &pass, unsigned long timeoutMs = 15000) {
    WiFi.begin(ssid.c_str(), pass.c_str());
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > timeoutMs) {
            WiFi.disconnect(true);
            return false;
        }
        delay(200);
    }
    return true;
}

void handleProvisioningSerial() {
    while (Serial.available()) {
        char c = (char)Serial.read();

        if (c == '\n' || c == '\r') {
            serialBuf.trim();
            if (serialBuf.length() == 0) {
                serialBuf = "";
                return;
            }

            JsonDocument doc;
            if (deserializeJson(doc, serialBuf) != DeserializationError::Ok) {
                serialBuf = "";
                return;
            }
            serialBuf = "";

            const char* cmd = doc["cmd"];
            if (!cmd) return;

            // ── {"cmd":"ping"} ──────────────────────────────
            if (strcmp(cmd, "ping") == 0) {
                Serial.printf("{\"status\":\"ready\",\"firmware\":\"%s\"}\n", FIRMWARE_VERSION);

            // ── {"cmd":"wifi","ssid":"...","pass":"..."} ────
            } else if (strcmp(cmd, "wifi") == 0) {
                const char* ssid = doc["ssid"];
                const char* pass = doc["pass"];
                if (!ssid || strlen(ssid) == 0) return;

                Serial.println("{\"status\":\"connecting\"}");

                // Se já estava conectado, derruba a sessão atual antes de reconectar
                if (wifiReady) {
                    wsServer.close();
                    WiFi.disconnect(true);
                    wifiReady = false;
                    delay(500);
                }

                if (tryConnectWifi(String(ssid), String(pass))) {
                    saveWifiCredentials(String(ssid), String(pass));

                    char resp[96];
                    snprintf(resp, sizeof(resp),
                        "{\"status\":\"connected\",\"ip\":\"%s\"}",
                        WiFi.localIP().toString().c_str());
                    Serial.println(resp);

                    Serial.printf("[Prov] Wi-Fi configurado — IP: %s\n",
                        WiFi.localIP().toString().c_str());

                    wsServer.begin();
                    wsServer.onEvent(onWebSocketEvent);
                    wifiReady = true;

                } else {
                    Serial.println("{\"status\":\"error\",\"message\":\"Falha ao conectar — verifique SSID e senha\"}");
                }
            }

        } else {
            if (serialBuf.length() < 256) serialBuf += c;
        }
    }
}

// ── WebSocket ──────────────────────────────────────────────────────────────────
void onWebSocketEvent(uint8_t client, WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_CONNECTED) {
        IPAddress ip = wsServer.remoteIP(client);
        Serial.printf("[WS] Cliente %u conectado — %s\n", client, ip.toString().c_str());
    } else if (type == WStype_DISCONNECTED) {
        Serial.printf("[WS] Cliente %u desconectado\n", client);
    }
}

void broadcastSensorData(float pressao, float temp) {
    char buf[64];
    if (isnan(temp)) {
        snprintf(buf, sizeof(buf),
            "{\"pressure\":%.2f,\"temperature\":null}", pressao);
    } else {
        snprintf(buf, sizeof(buf),
            "{\"pressure\":%.2f,\"temperature\":%.1f}", pressao, temp);
    }
    wsServer.broadcastTXT(buf);
}

// ── HTTP POST ──────────────────────────────────────────────────────────────────
void postTemperature(float temp) {
    if (isnan(temp)) return;
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[HTTP] Wi-Fi desconectado, pulando envio");
        return;
    }

    HTTPClient http;
    http.begin(BACKEND_URL);
    http.addHeader("Content-Type", "application/json");

    char body[64];
    snprintf(body, sizeof(body), "{\"value\":%.2f,\"boardId\":\"%s\"}", temp, BOARD_ID);

    int code = http.POST(body);
    if (code > 0) {
        Serial.printf("[HTTP] POST %d — temp=%.2f°C\n", code, temp);
    } else {
        Serial.printf("[HTTP] Erro: %s\n", http.errorToString(code).c_str());
    }
    http.end();
}

// ── Setup ──────────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);

    pinMode(ledPin, OUTPUT);
    digitalWrite(ledPin, LOW);

    pressureSensor.begin();
    tempSensor.begin();
    button.begin();

    // Tenta carregar credenciais salvas no NVS
    String ssid, pass;
    if (loadWifiCredentials(ssid, pass)) {
        Serial.printf("[WiFi] Credenciais salvas encontradas — conectando a \"%s\"...\n", ssid.c_str());

        if (tryConnectWifi(ssid, pass)) {
            Serial.printf("[WiFi] Conectado — IP: %s\n", WiFi.localIP().toString().c_str());
            wsServer.begin();
            wsServer.onEvent(onWebSocketEvent);
            wifiReady = true;
        } else {
            Serial.println("[WiFi] Falha com credenciais salvas — aguardando provisionamento serial");
        }
    } else {
        Serial.println("[Prov] Sem credenciais salvas — aguardando provisionamento serial");
        Serial.println("[Prov] Conecte via cabo USB e use o painel 'Configurar dispositivo'");
    }
}

// ── Loop ───────────────────────────────────────────────────────────────────────
void loop() {
    // Comandos serial aceitos em qualquer estado (provisionamento ou re-configuração)
    handleProvisioningSerial();

    if (!wifiReady) return;

    // Modo normal: WebSocket + sensores + HTTP
    wsServer.loop();
    button.update();

    unsigned long now = millis();
    if (now - lastSensorRead >= SENSOR_INTERVAL) {
        lastSensorRead = now;

        float pressao = pressureSensor.readPressureKpa();
        float temp    = tempSensor.readTemperature();

        bool alerta = pressao > PRESSAO_LIMITE;
        digitalWrite(ledPin, alerta ? HIGH : LOW);

        broadcastSensorData(pressao, temp);

        if (now - lastHttpPost >= HTTP_INTERVAL) {
            lastHttpPost = now;
            postTemperature(temp);
        }

        Serial.print("Pressao: ");
        Serial.print(pressao, 2);
        Serial.print(" kPa  |  Temperatura: ");
        Serial.print(isnan(temp) ? "ERRO" : String(temp, 1) + " C");
        Serial.println(alerta ? "  |  LED: ACESO" : "  |  LED: apagado");
    }
}
