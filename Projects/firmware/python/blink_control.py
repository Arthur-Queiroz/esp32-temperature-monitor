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

print("Conectado! Aguardando mensagem da placa...\n")

# Le a mensagem inicial do ESP32
while ser.in_waiting:
    print("[ESP32]", ser.readline().decode("utf-8", errors="ignore").strip())

while True:
    try:
        numero = input("\nQuantas vezes piscar? (ou 'sair' para encerrar): ").strip()
        if numero.lower() == "sair":
            break
        if not numero.isdigit() or int(numero) <= 0:
            print("Digite um numero inteiro positivo.")
            continue

        ser.write((numero + "\n").encode())

        # Aguarda e imprime resposta do ESP32
        time.sleep(0.3)
        while ser.in_waiting:
            print("[ESP32]", ser.readline().decode("utf-8", errors="ignore").strip())

        # Aguarda o tempo de execucao (300ms liga + 300ms desliga por piscada)
        tempo_espera = int(numero) * 0.6 + 0.5
        time.sleep(tempo_espera)
        while ser.in_waiting:
            print("[ESP32]", ser.readline().decode("utf-8", errors="ignore").strip())

    except KeyboardInterrupt:
        break

ser.close()
print("Conexao encerrada.")
