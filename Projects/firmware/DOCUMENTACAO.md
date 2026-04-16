# Documentação do Projeto — ESP32 com DHT11 e YF-S201

## Visão Geral

O projeto monitora **temperatura** (sensor DHT11) e **vazão de água** (sensor YF-S201) simultaneamente em um ESP32, controlando LEDs de alerta e um LED manual acionado por botão.

---

## Estrutura de Arquivos

```
src/
├── main.cpp                ← Lógica principal (orquestração)
├── temperature_sensor.h    ← Interface da classe TemperatureSensor
├── temperature_sensor.cpp  ← Implementação do sensor DHT11
├── flow_sensor.h           ← Interface da classe FlowSensor
└── flow_sensor.cpp         ← Implementação do sensor YF-S201 + interrupção
```

---

## Pinagem

| Constante       | Pino GPIO | Componente                          | Direção |
|-----------------|:---------:|-------------------------------------|---------|
| `ledPin`        | **26**    | LED principal (botão) — amarelo     | OUTPUT  |
| `buttonPin`     | **39**    | Botão do gelo                       | INPUT   |
| `flowPin`       | **35**    | YF-S201 (sinal)                     | INPUT   |
| `dhtPin`        | **32**    | NTC 10k (temperatura)               | INPUT   |
| `tempLedPin`    | **13**    | LED alerta temperatura — vermelho   | OUTPUT  |
| `flowAlertPin`  | **14**    | LED alerta vazão — verde            | OUTPUT  |
| *(reservado)*   | **33**    | LED — azul                          | OUTPUT  |
| *(reservado)*   | **36**    | Sensor de gás                       | INPUT   |

### Como trocar um pino

Todas as atribuições de pinos estão agrupadas no topo de `main.cpp` (linhas 6–11):

```cpp
const int ledPin       = 26;  // LED controlado pelo botão - amarelo
const int buttonPin    = 39;  // Botão do gelo
const int flowPin      = 35;  // YF-S201
const int dhtPin       = 32;  // NTC 10k
const int tempLedPin   = 13;  // LED de alerta de temperatura - vermelho
const int flowAlertPin = 14;  // LED de alerta de vazão insuficiente - verde
                              // azul - porta 33
                              // porta 36 gás
```

Basta alterar o número correspondente. Não é necessário mexer em nenhum outro arquivo.

> **Atenção:** Os pinos 34–39 do ESP32 são somente de entrada (não suportam OUTPUT nem pull-up interno).
> Os pinos `flowPin` (35) e `buttonPin` (39) funcionam corretamente nessa faixa pois são INPUT.
> Para o `buttonPin`, como não há pull-up interno, utilize um resistor externo de pull-up (ex.: 10 kΩ para 3.3V).

---

## Limites Configuráveis

Também em `main.cpp`, logo abaixo da pinagem:

```cpp
const float TEMP_THRESHOLD = 8.0f;   // °C  — acima disso o LED de temperatura acende
const float FLOW_THRESHOLD = 20.0f;  // L/min — abaixo disso o LED de vazão acende (com botão pressionado)
```

Altere esses valores conforme a necessidade da sua aplicação.

---

## Funcionamento do Código

### 1. Botão → LED principal (pino 26 — amarelo)

O botão usa `INPUT_PULLUP` (com resistor externo, pois GPIO 39 não tem pull-up interno), ou seja, em repouso lê `HIGH` e ao ser pressionado lê `LOW`.

- **Pressionar** o botão → `ledPin` vai para `HIGH` (LED acende)
- **Soltar** o botão → `ledPin` vai para `LOW` (LED apaga)

Um debounce de **50 ms** evita leituras falsas causadas pelo ruído mecânico do botão.

```
Botão pressionado  →  GPIO39 = LOW  →  LED amarelo (GPIO26) = ON
Botão solto        →  GPIO39 = HIGH →  LED amarelo (GPIO26) = OFF
```

---

### 2. Sensor de Temperatura — DHT11 (pino 32)

A classe `TemperatureSensor` encapsula a biblioteca DHT.

- Leitura realizada a cada **2 segundos** (`TEMP_INTERVAL = 2000 ms`)
- Se `temperatura > TEMP_THRESHOLD (8 °C)` → `tempLedPin` (pino 13) acende
- Se a leitura falhar (retorna `NaN`) → mensagem de erro no Serial

```
Temp > 8 °C  →  LED temperatura (GPIO13) = ON
Temp ≤ 8 °C  →  LED temperatura (GPIO13) = OFF
Leitura falha →  imprime erro no Serial
```

---

### 3. Sensor de Vazão — YF-S201 (pino 35)

A classe `FlowSensor` gerencia a contagem de pulsos via **interrupção de hardware**.

#### Como funciona a medição

O YF-S201 gera pulsos elétricos proporcionais ao fluxo de água:
- **7,5 pulsos por segundo** equivalem a **1 L/min**

A cada pulso, a função `onPulse()` (executada por interrupção) incrementa `_pulseCount`.

A cada **1 segundo**, o método `update()` é chamado no `loop()`:
1. Desativa a interrupção momentaneamente para ler `_pulseCount` com segurança
2. Calcula a vazão: `flowRate = pulsos / 7.5` (em L/min)
3. Acumula o total: `totalLitros += flowRate / 60`
4. Reativa a interrupção e retorna `true` sinalizando novo dado disponível

#### Lógica do alerta

O LED de alerta de vazão (pino 14) só é ativado **se o botão estiver pressionado**:

```
Botão solto               →  flowAlertPin = OFF  (sem alerta, apenas imprime no Serial)
Botão pressionado
  + vazão ≥ 20 L/min      →  flowAlertPin = OFF  (vazão OK)
  + vazão < 20 L/min      →  flowAlertPin = ON   (alerta: vazão insuficiente)
```

#### Por que usar interrupção?

Sem interrupção, pulsos rápidos do sensor poderiam ser perdidos enquanto o microcontrolador executa outras tarefas (leitura do DHT11, debounce do botão). A interrupção garante que **nenhum pulso seja ignorado**, independente do que o restante do código esteja fazendo.

---

### 4. Execução não bloqueante

Nenhuma lógica usa `delay()` para esperar (exceto o debounce de 50 ms, que é muito curto).

O tempo é controlado com `millis()` e variáveis de controle (`lastTempRead`, `_lastCalc`), permitindo que temperatura, vazão e botão sejam tratados **de forma independente e simultânea** no mesmo `loop()`.

```
loop() roda continuamente
  ├── verifica botão     (a cada mudança de estado)
  ├── lê temperatura     (a cada 2000 ms)
  └── calcula vazão      (a cada 1000 ms, via FlowSensor::update())
```

---

## Saída Serial (115200 baud)

| Prefixo         | Significado                                       |
|-----------------|---------------------------------------------------|
| `[BOTAO]`       | Evento de pressionar/soltar o botão               |
| `[TEMP]`        | Leitura de temperatura com estado do LED          |
| `[VAZAO]`       | Vazão atual em L/min e total acumulado em litros  |
| `[VAZAO] ALERTA`| Botão pressionado e vazão abaixo do limite        |
| `[VAZAO] OK`    | Botão pressionado e vazão dentro do esperado      |

---

## Diagrama de Conexão Resumido

```
ESP32
├── GPIO 26 ──[220Ω]──  LED amarelo (principal)      ── GND
├── GPIO 39 ──  Botão do gelo  ── GND                   (pull-up externo 10kΩ para 3.3V)
├── GPIO 35 ──  YF-S201 (sinal)
│              YF-S201 VCC ── 5V
│              YF-S201 GND ── GND
├── GPIO 32 ──  NTC 10k        (3.3V ── 10kΩ ── GPIO32 ── NTC ── GND)
├── GPIO 14 ──[220Ω]──  LED verde  (alerta vazão)    ── GND
├── GPIO 13 ──[220Ω]──  LED vermelho (alerta temp)   ── GND
├── GPIO 33 ──[220Ω]──  LED azul   (reservado)       ── GND
└── GPIO 36 ──  Sensor de gás  (reservado)
```

---

## Dependências (platformio.ini)

```ini
lib_deps =
    adafruit/DHT sensor library
    adafruit/Adafruit Unified Sensor
```
