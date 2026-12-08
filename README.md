# NES Emulator

**A Nintendo Entertainment System (NES) emulator written in C, using SDL2 and CMake.**

[🇧🇷 Português](#português) | [🇺🇸 English](#english)

---

# Português

## Sobre o projeto

O **NES Emulator** é um emulador de Nintendo Entertainment System (NES) desenvolvido em C, com o objetivo de reproduzir o funcionamento do console de maneira modular e organizada.

O projeto possui uma arquitetura dividida em componentes, permitindo trabalhar separadamente com CPU, memória, PPU, cartuchos, mapeadores e controles.

O emulador foi desenvolvido para aceitar diferentes jogos de NES, sem depender de um jogo específico. Super Mario Bros. foi utilizado como um dos primeiros jogos de teste.

## Funcionalidades

- Emulação da CPU do NES (Ricoh 2A03).
- Sistema de barramento e gerenciamento de memória.
- PPU para processamento gráfico.
- Carregamento de cartuchos e ROMs.
- Suporte a arquivos `.nes` e `.zip`.
- Implementação de mapeadores de cartucho.
- Sistema de controles.
- Interface gráfica utilizando SDL2.
- Seleção de ROM pela interface.
- Controles de pausa e reinicialização.
- Velocidades de emulação 1x e 2x.
- Configuração de teclas.
- Janelas de informações e controles.
- Organização multiplataforma com implementações específicas para Linux e Windows.

> A compatibilidade pode variar conforme o jogo, o mapeador e os recursos de hardware implementados.

## Tecnologias utilizadas

- **C11**
- **CMake**
- **SDL2**
- **SDL2_ttf**
- **libzip**
- **MinGW-w64**
- **vcpkg**

## Estrutura do projeto

```text
NES_Emulator/
├── include/
├── src/
│   ├── apu/
│   ├── bus/
│   ├── cartridge/
│   ├── controller/
│   ├── cpu/
│   ├── graphics/
│   ├── mapper/
│   ├── nes/
│   ├── ppu/
│   └── rom/
├── tests/
├── platform_linux/
├── platform_windows/
│   ├── graphics/
│   ├── resources/
│   ├── CMakeLists.txt
│   └── runtime/
├── roms/
├── CMakeLists.txt
└── README.md
```

A pasta `runtime/` representa o local recomendado para organizar as DLLs de execução caso você opte por mantê-las separadas. As DLLs necessárias devem estar acessíveis ao executável no momento da execução.

## Compilação no Linux

### Dependências

Instale:

- GCC
- CMake
- SDL2
- SDL2_ttf
- libzip
- pkg-config

### Compilar

Na raiz do projeto:

```bash
cmake -S . -B build
cmake --build build --parallel
```

### Executar

```bash
./build/platform_linux/NES_Emulator
```

## Compilação para Windows

A versão Windows utiliza uma implementação gráfica específica e compartilha o núcleo do emulador.

A compilação cruzada pode ser realizada no Linux utilizando:

- MinGW-w64
- CMake
- vcpkg

### Configurar

```bash
cmake -S platform_windows -B build-windows \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$HOME/vcpkg/scripts/buildsystems/vcpkg.cmake" \
  -DVCPKG_CHAINLOAD_TOOLCHAIN_FILE="$HOME/vcpkg/scripts/toolchains/mingw.cmake" \
  -DVCPKG_TARGET_TRIPLET=x64-mingw-dynamic \
  -DCMAKE_C_COMPILER=/usr/bin/x86_64-w64-mingw32-gcc \
  -DCMAKE_RC_COMPILER=/usr/bin/x86_64-w64-mingw32-windres
```

### Compilar

```bash
cmake --build build-windows --parallel
```

O executável gerado é:

```text
platform_windows/NES_Emulator_Win.exe
```

As dependências dinâmicas do vcpkg devem acompanhar o executável.

## Download para Windows

A versão compilada para Windows será disponibilizada na seção **GitHub Releases**.

**[Baixar a versão mais recente](../../releases/latest)**

O arquivo disponibilizado na Release é:

```text
NES_Emulator_Win.exe
```

As DLLs necessárias para execução ficam disponíveis no repositório, dentro de `platform_windows/`.

Para executar:

1. Baixe o executável na seção Releases.
2. Obtenha as DLLs de `platform_windows/` no repositório.
3. Coloque o executável e as DLLs necessárias na mesma pasta.
4. Mantenha a pasta `resources/` junto ao executável.
5. Execute `NES_Emulator_Win.exe`.

## Testes

O projeto possui testes automatizados utilizando CTest.

Os módulos testados são:

- CPU
- BUS
- ROM Loader
- Cartridge
- PPU
- NES
- Controller
- Mapper

Executar os testes:

```bash
ctest --test-dir build --output-on-failure
```

Último resultado verificado:

```text
100% tests passed, 0 tests failed out of 8
```

## ROMs

O emulador aceita ROMs nos formatos `.nes` e `.zip`.

As ROMs não são distribuídas junto ao projeto. Utilize jogos que você tenha direito de utilizar.

## Objetivos do projeto

- Melhorar a compatibilidade com jogos de NES.
- Aprimorar a precisão da emulação da CPU e da PPU.
- Expandir o suporte a mapeadores.
- Melhorar a sincronização entre os componentes.
- Aprimorar a interface gráfica.
- Expandir o suporte multiplataforma.

---

# English

## About

**NES Emulator** is a Nintendo Entertainment System (NES) emulator written in C, designed with a modular architecture and cross-platform support.

The project separates the main emulation components, including CPU, memory bus, PPU, cartridges, mappers, and controllers.

The emulator is designed to support multiple NES games rather than being tied to a specific title. Super Mario Bros. was used as one of the initial test games.

## Features

- NES CPU emulation (Ricoh 2A03).
- Memory bus and memory management.
- PPU graphics processing.
- Cartridge and ROM loading.
- `.nes` and `.zip` file support.
- Cartridge mapper implementations.
- Controller support.
- SDL2 graphical interface.
- ROM selection through the GUI.
- Pause and reset controls.
- 1x and 2x emulation speeds.
- Configurable keyboard controls.
- Information and controls windows.
- Cross-platform project structure with separate Linux and Windows implementations.

> Compatibility may vary depending on the game, mapper, and implemented hardware features.

## Technologies

- **C11**
- **CMake**
- **SDL2**
- **SDL2_ttf**
- **libzip**
- **MinGW-w64**
- **vcpkg**

## Project structure

```text
NES_Emulator/
├── include/
├── src/
├── tests/
├── platform_linux/
├── platform_windows/
├── roms/
├── CMakeLists.txt
└── README.md
```

The Linux and Windows platform implementations use the shared emulation core.

## Building on Linux

### Requirements

- GCC
- CMake
- SDL2
- SDL2_ttf
- libzip
- pkg-config

### Build

From the project root:

```bash
cmake -S . -B build
cmake --build build --parallel
```

### Run

```bash
./build/platform_linux/NES_Emulator
```

## Building for Windows

The Windows version uses a platform-specific graphics implementation while sharing the emulator core.

Cross-compilation from Linux is supported through:

- MinGW-w64
- CMake
- vcpkg

### Configure

```bash
cmake -S platform_windows -B build-windows \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$HOME/vcpkg/scripts/buildsystems/vcpkg.cmake" \
  -DVCPKG_CHAINLOAD_TOOLCHAIN_FILE="$HOME/vcpkg/scripts/toolchains/mingw.cmake" \
  -DVCPKG_TARGET_TRIPLET=x64-mingw-dynamic \
  -DCMAKE_C_COMPILER=/usr/bin/x86_64-w64-mingw32-gcc \
  -DCMAKE_RC_COMPILER=/usr/bin/x86_64-w64-mingw32-windres
```

### Build

```bash
cmake --build build-windows --parallel
```

The generated executable is:

```text
platform_windows/NES_Emulator_Win.exe
```

Required runtime DLLs must accompany the executable.

## Windows Download

Precompiled Windows releases will be published through **GitHub Releases**.

**[Download the latest release](../../releases/latest)**

The release asset is:

```text
NES_Emulator_Win.exe
```

Required DLL dependencies are available in the repository under `platform_windows/`.

To run the emulator:

1. Download the executable from GitHub Releases.
2. Obtain the required DLLs from `platform_windows/` in the repository.
3. Place the executable and required DLLs in the same directory.
4. Keep the `resources/` directory alongside the executable.
5. Run `NES_Emulator_Win.exe`.

## Tests

The project uses CTest for automated testing.

Tested modules:

- CPU
- BUS
- ROM Loader
- Cartridge
- PPU
- NES
- Controller
- Mapper

Run the tests:

```bash
ctest --test-dir build --output-on-failure
```

Latest verified result:

```text
100% tests passed, 0 tests failed out of 8
```

## ROMs

The emulator supports `.nes` and `.zip` ROM files.

ROM files are not distributed with this project. Only use games you are legally entitled to use.

## Project goals

- Improve NES game compatibility.
- Improve CPU and PPU emulation accuracy.
- Expand mapper support.
- Improve synchronization between emulation components.
- Improve the graphical interface.
- Expand cross-platform support.

---

**Developed as an educational and software development project.**
