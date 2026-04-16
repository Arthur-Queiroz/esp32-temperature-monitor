import serial
import serial.tools.list_ports
import time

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

ser = serial.Serial(porta, 115200, timeout=1)
time.sleep(2)  # aguarda o ESP32 reiniciar apos conexao

print("Conectado! Monitorando o botao (Ctrl+C para sair)...\n")

# Le a mensagem inicial do ESP32
while ser.in_waiting:
    print("[ESP32]", ser.readline().decode("utf-8", errors="ignore").strip())

try:
    while True:
        if ser.in_waiting:
            linha = ser.readline().decode("utf-8", errors="ignore").strip()
            if linha:
                print("[ESP32]", linha)
        time.sleep(0.01)
except KeyboardInterrupt:
    pass

ser.close()
print("Conexao encerrada.")
