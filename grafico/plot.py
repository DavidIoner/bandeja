import matplotlib.pyplot as plt

# Caminho para o arquivo 
arquivo = 'dados/dados8.txt'


# Lê os valores do arquivo
with open(arquivo, 'r') as f:
    pesos = [float(linha.strip()) for linha in f if linha.strip()]

# Cria o gráfico
plt.plot(pesos, marker='o')
plt.title('Leitura de Pesos')
plt.xlabel('Leitura nº')
plt.ylabel('Peso (kg)')
plt.grid(True)
plt.tight_layout()
plt.show()
