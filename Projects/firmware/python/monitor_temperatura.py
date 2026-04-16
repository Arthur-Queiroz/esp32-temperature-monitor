import serial
import serial.tools.list_ports
import time
from datetime import datetime

def escolher_porta():
    portas = list(serial.tools.list_ports.comports())
    if not portas:
        print("Nenhuma porta serial encontrada. Verifique se o ESP32 esta conectado.")
        exit()
    if len(portas) == 1:
        return portas[0].device
    print("Portas disponiveis:")
    for i, p in enumerate(portas):
        print(f"  [{i}] {p.device} - {p.description}")
    idx = int(input("Escolha o numero da porta: "))
    return portas[idx].device

porta = escolher_porta()
print(f"Conectando em {porta}...")

ser = serial.Serial()
ser.port = porta
ser.baudrate = 115200
ser.timeout = 1
ser.dtr = False
ser.rts = False
ser.open()
time.sleep(1)

print("Monitorando temperatura... (Ctrl+C para encerrar)\n")
print(f"{'Horario':<12} {'Temperatura':>12}  Status")
print("-" * 40)

min_temp = float("inf")
max_temp = float("-inf")

try:
    while True:
        linha = ser.readline().decode("utf-8", errors="ignore").strip()
        if not linha:
            continue

        if linha.startswith("Temperatura:"):
            try:
                valor = float(linha.split(":")[1].replace("C", "").strip())
                min_temp = min(min_temp, valor)
                max_temp = max(max_temp, valor)
                horario = datetime.now().strftime("%H:%M:%S")
                status = "QUENTE" if valor > 23.0 else "normal"
                print(f"{horario:<12} {valor:>10.1f} C  {status}")
            except ValueError:
                pass
        else:
            print(f"[ESP32] {linha}")

except KeyboardInterrupt:
    pass

ser.close()

if min_temp != float("inf"):
    print("\n--- Resumo da sessao ---")
    print(f"Minima: {min_temp:.1f} C")
    print(f"Maxima: {max_temp:.1f} C")

print("Conexao encerrada.")
