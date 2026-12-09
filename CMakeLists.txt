
cmake_minimum_required(VERSION 3.16)

project(NES_Emulator C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# ============================================================
# DEPENDENCIAS POR PLATAFORMA
# ============================================================

if(WIN32)

    # Dependencias instaladas nativamente no Windows,
    # preferencialmente pelo gerenciador vcpkg.

    find_package(SDL2 CONFIG REQUIRED)
    find_package(SDL2_ttf CONFIG REQUIRED)
    find_package(unofficial-libzip CONFIG REQUIRED)

    set(NES_PLATFORM_NAME "platform_windows")
    set(NES_EXECUTABLE_NAME "NES_Emulator_Win")

    set(NES_LIBRARIES
        unofficial::libzip::libzip
        SDL2::SDL2
        SDL2_ttf::SDL2_ttf
    )

elseif(UNIX)

    # Dependencias da versao Linux.

    find_package(PkgConfig REQUIRED)

    pkg_check_modules(LIBZIP REQUIRED IMPORTED_TARGET libzip)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
    pkg_check_modules(SDL2_TTF REQUIRED IMPORTED_TARGET SDL2_ttf)

    set(NES_PLATFORM_NAME "platform_linux")
    set(NES_EXECUTABLE_NAME "NES_Emulator")

    set(NES_LIBRARIES
        PkgConfig::LIBZIP
        PkgConfig::SDL2
        PkgConfig::SDL2_TTF
    )

else()

    message(FATAL_ERROR "Sistema operacional nao suportado.")

endif()

# ============================================================
# BIBLIOTECA PRINCIPAL
# ============================================================

add_library(nes_core STATIC
    src/cpu/cpu.c
    src/cpu/opcodes.c
    src/bus/bus.c
    src/rom/rom_loader.c
    src/cartridge/cartridge.c
    src/ppu/ppu.c
    src/nes/nes.c
    src/graphics/graphics.c
    src/controller/controller.c
    src/apu/apu.c
    src/mapper/mapper.c
    src/mapper/mapper_000.c
    src/mapper/mapper_002.c
    src/mapper/mapper_001.c
)

target_include_directories(nes_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(nes_core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/cpu
)

target_link_libraries(nes_core PUBLIC
    ${NES_LIBRARIES}
)

# Opcoes de compilacao conforme o compilador.

if(MSVC)

    target_compile_options(nes_core PRIVATE /W4)

else()

    target_compile_options(nes_core PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

endif()

# ============================================================
# EXECUTAVEL PRINCIPAL
# ============================================================

add_executable(nes_emulator
    src/main.c
)

target_link_libraries(nes_emulator PRIVATE nes_core)

set_target_properties(nes_emulator PROPERTIES
    OUTPUT_NAME "${NES_EXECUTABLE_NAME}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${NES_PLATFORM_NAME}"
)

# ============================================================
# TESTES
# ============================================================

include(CTest)

if(BUILD_TESTING)

    # Mantem assert() ativo mesmo em builds Release.
    # Esta configuracao e aplicada aos alvos criados abaixo.

    if(MSVC)
        add_compile_options(/UNDEBUG)
    else()
        add_compile_options(-UNDEBUG)
    endif()

    add_executable(cpu_tests tests/cpu_tests.c)
    target_link_libraries(cpu_tests PRIVATE nes_core)

    add_executable(bus_tests tests/bus_tests.c)
    target_link_libraries(bus_tests PRIVATE nes_core)

    add_executable(rom_loader_tests tests/rom_loader_tests.c)
    target_link_libraries(rom_loader_tests PRIVATE nes_core)

    add_executable(cartridge_tests tests/cartridge_tests.c)
    target_link_libraries(cartridge_tests PRIVATE nes_core)

    add_executable(ppu_tests tests/ppu_tests.c)
    target_link_libraries(ppu_tests PRIVATE nes_core)

    add_executable(nes_tests tests/nes_tests.c)
    target_link_libraries(nes_tests PRIVATE nes_core)

    add_executable(controller_tests tests/controller_tests.c)
    target_link_libraries(controller_tests PRIVATE nes_core)

    add_executable(mapper_tests tests/mapper_tests.c)
    target_link_libraries(mapper_tests PRIVATE nes_core)

    add_test(NAME CPU_Tests COMMAND cpu_tests)
    add_test(NAME BUS_Tests COMMAND bus_tests)
    add_test(NAME ROM_Loader_Tests COMMAND rom_loader_tests)
    add_test(NAME Cartridge_Tests COMMAND cartridge_tests)
    add_test(NAME PPU_Tests COMMAND ppu_tests)
    add_test(NAME NES_Tests COMMAND nes_tests)
    add_test(NAME Controller_Tests COMMAND controller_tests)
    add_test(NAME Mapper_Tests COMMAND mapper_tests)

    set_tests_properties(
        ROM_Loader_Tests
        Cartridge_Tests
        NES_Tests
        PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )

endif()
