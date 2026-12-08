
cmake_minimum_required(VERSION 3.16)

project(NES_Emulator_Win C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Raiz do projeto
get_filename_component(
    NES_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/.."
    ABSOLUTE
)

# Bibliotecas
find_package(SDL2 CONFIG REQUIRED)
find_package(SDL2_ttf CONFIG REQUIRED)
find_package(libzip CONFIG REQUIRED)

# Núcleo do emulador e implementação gráfica Windows
add_library(nes_core_windows STATIC
    "${NES_ROOT}/src/cpu/cpu.c"
    "${NES_ROOT}/src/cpu/opcodes.c"
    "${NES_ROOT}/src/bus/bus.c"
    "${NES_ROOT}/src/rom/rom_loader.c"
    "${NES_ROOT}/src/cartridge/cartridge.c"
    "${NES_ROOT}/src/ppu/ppu.c"
    "${NES_ROOT}/src/nes/nes.c"
    "${NES_ROOT}/src/controller/controller.c"
    "${NES_ROOT}/src/apu/apu.c"
    "${NES_ROOT}/src/mapper/mapper.c"
    "${NES_ROOT}/src/mapper/mapper_000.c"
    "${NES_ROOT}/src/mapper/mapper_001.c"
    "${NES_ROOT}/src/mapper/mapper_002.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/graphics/graphics.c"
)

target_include_directories(nes_core_windows PUBLIC
    "${NES_ROOT}/include"
)

target_include_directories(nes_core_windows PRIVATE
    "${NES_ROOT}/src/cpu"
)

target_link_libraries(nes_core_windows PUBLIC
    SDL2::SDL2
    SDL2_ttf::SDL2_ttf
    libzip::zip
    comdlg32
)

if(MSVC)
    target_compile_options(nes_core_windows PRIVATE /W4)
    target_compile_definitions(nes_core_windows PRIVATE
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
else()
    target_compile_options(nes_core_windows PRIVATE
        -Wall -Wextra -Wpedantic
    )
    target_compile_definitions(nes_core_windows PRIVATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )
endif()

# Executável Windows
add_executable(
    NES_Emulator_Win
    "${NES_ROOT}/src/main.c"
)

target_link_libraries(NES_Emulator_Win PRIVATE
    SDL2::SDL2main
    nes_core_windows
)

# Gerar o executável diretamente em platform_windows/
set_target_properties(NES_Emulator_Win PROPERTIES
    OUTPUT_NAME "NES_Emulator_Win"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# Diretório de DLLs instalado pelo vcpkg
if(DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
    set(VCPKG_DLL_DIR
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin"
    )

    if(EXISTS "${VCPKG_DLL_DIR}")
        add_custom_command(TARGET NES_Emulator_Win POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${VCPKG_DLL_DIR}"
                "${CMAKE_CURRENT_SOURCE_DIR}"
            COMMENT "Copiando DLLs do vcpkg para platform_windows"
        )
    else()
        message(WARNING
            "Diretorio de DLLs do vcpkg nao encontrado: ${VCPKG_DLL_DIR}"
        )
    endif()
else()
    message(WARNING
        "Variaveis do vcpkg nao encontradas. DLLs nao serao copiadas automaticamente."
    )
endif()

# Copiar recursos para platform_windows/resources
add_custom_command(TARGET NES_Emulator_Win POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
    COMMENT "Verificando recursos do emulador"
)
