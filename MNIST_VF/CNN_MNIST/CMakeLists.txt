# ====================================================================================
# 1. BLOCO DE CONFIGURAÇÃO DA EXTENSÃO (NÃO EDITE)
# ====================================================================================
cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================

# 2. INICIALIZAÇÃO DO SDK
# Configura o tipo de placa (padrão pico_w, mas pode ser sobrescrito)
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Importa o SDK (deve existir o arquivo pico_sdk_import.cmake na pasta)
include(pico_sdk_import.cmake)

project(cnn_mnist C CXX ASM)

# Inicializa o SDK
pico_sdk_init()

# ====================================================================================
# 3. CONFIGURAÇÃO DO TENSORFLOW LITE MICRO (Crítico para evitar erros)
# ====================================================================================

# DESABILITA testes e exemplos para evitar erros de "caminho muito longo" no Windows
set(BUILD_TESTING OFF CACHE BOOL "Disable building tests" FORCE)
set(PICO_TFLMICRO_BUILD_TESTS OFF CACHE BOOL "Disable pico-tflmicro tests" FORCE)
set(PICO_TFLMICRO_BUILD_EXAMPLES OFF CACHE BOOL "Disable pico-tflmicro examples" FORCE)
set(PICO_TFLMICRO_BUILD_BENCHMARKS OFF CACHE BOOL "Disable pico-tflmicro benchmarks" FORCE)

# Adiciona a biblioteca TFLM (certifique-se que a pasta 'pico-tflmicro' existe)
add_subdirectory(pico-tflmicro pico-tflmicro-build EXCLUDE_FROM_ALL)

# Detecta automaticamente o nome correto da biblioteca TFLM (varia conforme a versão)
set(TFLM_TARGET "")
foreach(candidate IN ITEMS pico_tflmicro pico-tflmicro tflmicro pico_tflmicro_lib)
    if(TARGET ${candidate})
        set(TFLM_TARGET ${candidate})
        break()
    endif()
endforeach()

if(TFLM_TARGET STREQUAL "")
    message(FATAL_ERROR "ERRO: Não foi possível encontrar o target da biblioteca pico-tflmicro.")
endif()

# ====================================================================================
# 4. CONFIGURAÇÃO DO SEU EXECUTÁVEL
# ====================================================================================

# Cria o executável incluindo seu código C e o wrapper C++
add_executable(cnn_mnist
    cnn_mnist.c
    tflm_wrapper.cpp
)

# Nomes de saída
pico_set_program_name(cnn_mnist "cnn_mnist")
pico_set_program_version(cnn_mnist "0.1")

# Habilita USB (para o Serial funcionar no PC) e desabilita UART
pico_enable_stdio_uart(cnn_mnist 0)
pico_enable_stdio_usb(cnn_mnist 1)

# Inclui os headers da pasta atual
target_include_directories(cnn_mnist PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

# Linka com as bibliotecas necessárias
target_link_libraries(cnn_mnist PRIVATE
    pico_stdlib
    pico_cyw43_arch_none
    ${TFLM_TARGET}
)

# Gera os arquivos finais (.uf2, .hex, etc)
pico_add_extra_outputs(cnn_mnist)