import serial
import os

# Pasta de destino
pasta_destino = r'D:\UTF\picking\grafico'
base_nome = 'dados'
extensao = '.txt'

# Gera nome de arquivo incremental
contador = 1
while True:
    nome_arquivo = f"{base_nome}{contador if contador > 1 else ''}{extensao}"
    caminho_arquivo = os.path.join(pasta_destino, nome_arquivo)
    if not os.path.exists(caminho_arquivo):
        break
    contador += 1

# Abre conexão serial 
porta_serial = 'COM3'  
baudrate = 115200

with serial.Serial(porta_serial, baudrate, timeout=1) as ser, open(caminho_arquivo, 'w') as f:
    print(f"Gravando dados em: {caminho_arquivo}")
    try:
        while True:
            linha = ser.readline().decode().strip()
            if linha:
                f.write(linha + '\n')
                print(linha)
    except KeyboardInterrupt:
        print("\nGravação finalizada.")
