/**
 * @file cnn_mnist.c
 * @brief Inferência via Serial USB - Adaptado para Protocolo PC -> RP2040
 */

#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "tflm_wrapper.h"

// Função auxiliar: quantiza float para int8
static int8_t quantize_f32_to_i8(float x, float scale, int zp) {
    long q = lroundf(x / scale) + zp;
    if (q < -128) q = -128;
    if (q >  127) q = 127;
    return (int8_t)q;
}

// Função auxiliar: índice do maior valor
static int argmax_i8(const int8_t* v, int n) {
    int best = 0;
    int8_t bestv = v[0];
    for (int i = 1; i < n; i++) {
        if (v[i] > bestv) { bestv = v[i]; best = i; }
    }
    return best;
}

int main() {
    stdio_init_all();
    sleep_ms(2000); // Aguarda conexão USB

    // Inicializa TFLM (usa o modelo do arquivo .h)
    if (tflm_init() != 0) {
        printf("Erro: Falha ao inicializar TFLM.\n");
        while (1) tight_loop_contents();
    }

    // Obtém ponteiros e metadados do modelo
    int in_bytes = 0;
    int8_t* in_ptr = tflm_input_ptr(&in_bytes);
    float in_scale = tflm_input_scale();
    int   in_zp    = tflm_input_zero_point();

    int out_bytes = 0;
    int8_t* out_ptr = tflm_output_ptr(&out_bytes);
    float out_scale = tflm_output_scale();
    int   out_zp    = tflm_output_zero_point();

    printf("=== Sistema Pronto ===\n");
    printf("Envie %d bytes via Serial.\n", in_bytes);

    // Buffer para receber dados crus da Serial (0-255)
    // O tamanho máximo suportado aqui é para garantir, mas usaremos in_bytes
    uint8_t image_buffer[4096]; 

    while (true) {
        // 1. Handshake: Envia caractere indicando que está pronto
        printf("@"); 

        // 2. Leitura: Aguarda chegar os bytes da imagem
        for (int i = 0; i < in_bytes; i++) {
            // getchar() bloqueia até receber um byte
            image_buffer[i] = getchar();
        }

        // 3. Pré-processamento e Cópia para o Tensor
        // Seu notebook treinou com: pixel normalizado (0.0 a 1.0)
        // O modelo espera int8. Fórmula: q = (x / scale) + zp
        for (int i = 0; i < in_bytes; i++) {
            float pixel_norm = (float)image_buffer[i] / 255.0f;
            in_ptr[i] = quantize_f32_to_i8(pixel_norm, in_scale, in_zp);
        }

        // 4. Inferência
        if (tflm_invoke() != 0) {
            printf("Erro na execucao do modelo.\n");
            continue;
        }

        // 5. Pós-processamento (Argmax)
        int pred = argmax_i8(out_ptr, 10);
        
        // Pega a confiança (probabilidade) do vencedor
        float confidence = ((float)(out_ptr[pred] - out_zp) * out_scale) * 100.0f;

        // 6. Resposta para o PC
        printf("PRED:%d|CONF:%.1f\n", pred, confidence);
    }

    return 0;
}