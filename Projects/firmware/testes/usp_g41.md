# Sensor de Pressão USP G41

## Como funciona o sensor

O USP G41 é um sensor de pressão analógico para gás. Internamente, ele usa um elemento piezoresistivo: quando a pressão do gás comprime o elemento, sua resistência elétrica muda, alterando a tensão de saída.

A saída é uma tensão analógica proporcional à pressão aplicada:

```
Pressao minima → V_MIN (tipico: 0.5V)
Pressao maxima → V_MAX (tipico: 4.5V)
```

O ESP32 lê essa tensão pelo pino analógico (ADC de 12 bits, 0–4095) e converte para kPa via interpolação linear.

---

## Conexões

| Pino do sensor | Conectar em |
|---|---|
| VCC | 3.3V do ESP32 |
| GND | GND do ESP32 |
| Sinal (OUT) | GPIO34 do ESP32 |

> **GPIO34** é somente-entrada no ESP32 — não possui pull-up interno, mas para saída analógica de tensão isso não é um problema.

---

## Circuito

```
3.3V ──────────── VCC (G41)
GND  ──────────── GND (G41)
GPIO34 ─────────── OUT (G41)
```

---

## Como o código funciona

### 1. Leitura com média de amostras

Para reduzir ruído, são feitas 10 leituras consecutivas e calcula-se a média:

```cpp
for (int i = 0; i < NUM_AMOSTRAS; i++) {
    soma += analogRead(pressPin);
    delay(2);
}
int leitura = soma / NUM_AMOSTRAS;
```

### 2. Conversão ADC → Tensão

O valor ADC (0–4095) é convertido para tensão real:

```
tensao = leitura × 3.3V / 4095
```

### 3. Conversão Tensão → Pressão (interpolação linear)

```
pressao = (tensao - V_MIN) / (V_MAX - V_MIN) × (P_MAX - P_MIN) + P_MIN
```

Exemplo com valores típicos (0.5V–4.5V → 0–100 kPa):

| Tensão lida | Pressão calculada |
|---|---|
| 0.5V | 0 kPa |
| 2.5V | 50 kPa |
| 4.5V | 100 kPa |

### 4. Alerta por LED

Se a pressão ultrapassar `PRESSAO_LIMITE`, o LED embutido (GPIO2) acende:

```cpp
if (pressao > PRESSAO_LIMITE) {
    digitalWrite(ledPin, HIGH);
}
```

---

## Calibração

Os valores padrão no código são estimativas típicas. Para calibrar com o seu sensor, consulte o datasheet e ajuste as constantes:

```cpp
const float V_MIN  = 0.5f;    // tensao de saida na pressao minima (V)
const float V_MAX  = 4.5f;    // tensao de saida na pressao maxima (V)
const float P_MIN  = 0.0f;    // pressao minima da faixa (kPa)
const float P_MAX  = 100.0f;  // pressao maxima da faixa (kPa)
```

---

## Saída no Serial Monitor

```
Sensor de pressao USP G41 iniciado
Pressao: 23.50 kPa | LED: apagado
Pressao: 47.80 kPa | LED: apagado
Pressao: 12.30 kPa | LED: ACESO (pressao alta)
```

> Monitor configurado para **115200 baud**.

---

## Tabela de conversão kPa → PSI

> Fórmula: `PSI = kPa × 0.145038`

| kPa | PSI (aprox.) |
|-----|--------------|
| 0   | 0.00         |
| 5   | 0.73         |
| 10  | 1.45         |
| 15  | 2.18         |
| 20  | 2.90         |
| 25  | 3.63         |
| 30  | 4.35         |
| 35  | 5.08         |
| 40  | 5.80         |
| 45  | 6.53         |
| 50  | 7.25         |
| 55  | 7.98         |
| 60  | 8.70         |
| 65  | 9.43         |
| 70  | 10.15        |
| 75  | 10.88        |
| 80  | 11.60        |
| 85  | 12.33        |
| 90  | 13.05        |
| 95  | 13.78        |
| 100 | 14.50        |
