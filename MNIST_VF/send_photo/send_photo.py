import serial
import time
import numpy as np
from PIL import Image

# === CONFIGURAÇÕES ===
SERIAL_PORT = 'COM5'       # Confirme se ainda é a COM5 no Gerenciador
BAUD_RATE = 115200
IMAGE_PATH = "imagens_teste/digit_7.png" # Teste com o número 7 (ou outro que gerou)
# =====================

def enviar_imagem_forcado():
    ser = None
    try:
        print(f"🔌 Abrindo porta {SERIAL_PORT}...")
        ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
        
        # IMPORTANTE: Força o reinício da comunicação serial (DTR)
        ser.dtr = False
        time.sleep(0.5)
        ser.dtr = True
        time.sleep(2) # Tempo para a placa "acordar"
        
        ser.reset_input_buffer()
        print("✅ Conectado!")

        # 1. Tenta ouvir o '@' por 3 segundos
        print("👂 Ouvindo se a placa pede dados (@)...")
        start_wait = time.time()
        sinal_recebido = False
        
        while (time.time() - start_wait) < 3.0:
            if ser.in_waiting > 0:
                char = ser.read().decode('utf-8', errors='ignore')
                if char == '@':
                    sinal_recebido = True
                    print("🚀 Sinal (@) RECEBIDO! A placa está pronta.")
                    break
        
        if not sinal_recebido:
            print("⚠️ Tempo esgotado esperando '@'.")
            print("🤔 A placa deve estar esperando calada. Vou enviar mesmo assim!")

        # 2. Carrega e prepara a imagem
        img = Image.open(IMAGE_PATH).convert("RGB")
        img = img.resize((32, 32))
        img_bytes = np.array(img, dtype=np.uint8).tobytes()

        print(f"📤 Enviando {len(img_bytes)} bytes...")
        ser.write(img_bytes)
        ser.flush()

        # 3. Lê a resposta
        print("⏳ Aguardando predição...")
        start_time = time.time()
        while (time.time() - start_time) < 5:
            if ser.in_waiting > 0:
                linha = ser.readline().decode('utf-8', errors='ignore').strip()
                if linha:
                    print(f"🤖 RESPOSTA: {linha}")
                    if "PRED" in linha:
                        break
        
    except Exception as e:
        print(f"❌ Erro: {e}")
    finally:
        if ser and ser.is_open:
            ser.close()
            print("🔒 Porta fechada.")

if __name__ == "__main__":
    enviar_imagem_forcado()