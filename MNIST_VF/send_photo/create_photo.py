import os
import numpy as np
import tensorflow as tf
from PIL import Image

# 1. Carregar dataset MNIST original
print("Carregando MNIST...")
(_, _), (x_test, y_test) = tf.keras.datasets.mnist.load_data()

# 2. Criar pasta para salvar
OUTPUT_DIR = "imagens_teste"
if not os.path.exists(OUTPUT_DIR):
    os.makedirs(OUTPUT_DIR)

print(f"Salvando imagens em '{OUTPUT_DIR}'...")

# 3. Encontrar e salvar o primeiro exemplo de cada dígito (0 a 9)
numeros_encontrados = set()

for i in range(len(y_test)):
    digito = y_test[i]
    
    # Se ainda não salvamos este número, vamos processar
    if digito not in numeros_encontrados:
        # Pega a imagem crua (28x28)
        img_array = x_test[i]
        
        # Converte para objeto de Imagem PIL
        img = Image.fromarray(img_array)
        
        # O modelo espera RGB (3 canais) e 32x32, igual ao treinamento
        img = img.convert("RGB")
        img = img.resize((32, 32))
        
        # Salva o arquivo
        nome_arquivo = f"{OUTPUT_DIR}/digit_{digito}.png"
        img.save(nome_arquivo)
        
        print(f"Salvo: {nome_arquivo}")
        numeros_encontrados.add(digito)
    
    # Se já achou todos de 0 a 9, para
    if len(numeros_encontrados) == 10:
        break

print("\nConcluído! Agora use essas imagens no script 'envia_pc.py'.")