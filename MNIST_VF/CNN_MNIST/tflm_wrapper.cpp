/**
 * @file tflm_wrapper.cpp
 * @brief Wrapper para inicializar o TFLM e rodar inferência - CORREÇÃO PACK
 */

#include "tflm_wrapper.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/schema/schema_generated.h"

// Inclui seu modelo convertido
#include "mnist_cnn_int8_model.h"

// Área de memória para o TFLM (Tensor Arena)
const int kTensorArenaSize = 60 * 1024;
// Alinhamento de 16 bytes é importante para o RP2040
alignas(16) uint8_t tensor_arena[kTensorArenaSize];

// Variáveis globais do TFLM
tflite::MicroInterpreter* interpreter = nullptr;
const tflite::Model* model = nullptr;
TfLiteTensor* input_tensor = nullptr;
TfLiteTensor* output_tensor = nullptr;

// Tamanho do resolver mantido em 20 (seguro para essas ops)
static tflite::MicroMutableOpResolver<20> resolver; 

int tflm_init() {
    tflite::InitializeTarget();

    // 1. Carregar o modelo
    model = tflite::GetModel(mnist_cnn_int8_model);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        return -1; // Versão incorreta
    }

    // 2. Registrar operações (Incluindo a nova PACK)
    
    // Camadas de Convolução e Pooling
    resolver.AddConv2D();
    resolver.AddMaxPool2D();
    resolver.AddRelu();
    
    // Manipulação de Formato (Essencial para Flatten)
    resolver.AddReshape();
    resolver.AddShape();
    resolver.AddStridedSlice();
    resolver.AddPack();          // <--- CORREÇÃO AQUI (Adicionando PACK)
    
    // Classificação
    resolver.AddFullyConnected();
    resolver.AddSoftmax();
    
    // Operações Matemáticas e de Quantização
    resolver.AddQuantize();
    resolver.AddDequantize();
    resolver.AddMul();
    resolver.AddAdd();
    resolver.AddSub();
    resolver.AddMean();

    // 3. Criar o Interpretador
    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, kTensorArenaSize, nullptr
    );
    interpreter = &static_interpreter;

    // 4. Alocar memória para os tensores
    if (interpreter->AllocateTensors() != kTfLiteOk) {
        return -2; // Falha de alocação
    }

    // 5. Obter ponteiros
    input_tensor = interpreter->input(0);
    output_tensor = interpreter->output(0);

    return 0; // Sucesso
}

int8_t* tflm_input_ptr(int* size) {
    if (!input_tensor) return nullptr;
    if (size) *size = input_tensor->bytes;
    return input_tensor->data.int8;
}

float tflm_input_scale() { return input_tensor ? input_tensor->params.scale : 1.0f; }
int tflm_input_zero_point() { return input_tensor ? input_tensor->params.zero_point : 0; }

int8_t* tflm_output_ptr(int* size) {
    if (!output_tensor) return nullptr;
    if (size) *size = output_tensor->bytes;
    return output_tensor->data.int8;
}

float tflm_output_scale() { return output_tensor ? output_tensor->params.scale : 1.0f; }
int tflm_output_zero_point() { return output_tensor ? output_tensor->params.zero_point : 0; }

int tflm_invoke() {
    if (!interpreter) return -1;
    if (interpreter->Invoke() != kTfLiteOk) return -1;
    return 0;
}