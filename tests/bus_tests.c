
#include "bus.h"
#include "cpu.h"
#include "cartridge.h"
#include "ppu.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* Testa a integração entre CPU e BUS usando RAM */
static void test_cpu_bus_integration(void) {
    CPU cpu;
    Bus bus;

    cpu_init(&cpu);
    bus_init(&bus);

    cpu.bus = &bus;

    bus_write(&bus, 0x0600, 0xA9); // LDA #$42
    bus_write(&bus, 0x0601, 0x42);

    cpu.pc = 0x0600;

    cpu_step(&cpu);

    assert(cpu.a == 0x42);
    assert(cpu.pc == 0x0602);
    assert(cpu.cycles == 2);

    printf("[OK] Integracao CPU + BUS - LDA imediato pela RAM\n");
}

/* Testa a integração entre CPU, BUS e Cartridge */
static void test_cpu_cartridge_integration(void) {
    CPU cpu;
    Bus bus;
    Cartridge cartridge;

    uint8_t prg_rom[32768] = {0};

    /* Programa: LDA #$42 */
    prg_rom[0] = 0xA9;
    prg_rom[1] = 0x42;

    cartridge = (Cartridge){0};
    cartridge.mapper = 0;
    cartridge.prg_rom = prg_rom;
    cartridge.prg_rom_size = sizeof(prg_rom);

    cpu_init(&cpu);
    bus_init(&bus);

    cpu.bus = &bus;
    bus.cartridge = &cartridge;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x42);
    assert(cpu.pc == 0x8002);
    assert(cpu.cycles == 2);

    printf("[OK] Integracao CPU + BUS + Cartridge\n");
}

/* Testa o espelhamento de uma PRG ROM de 16 KB */
static void test_cartridge_prg_16k(void) {
    Bus bus;
    Cartridge cartridge;

    uint8_t prg_rom[16384];

    for (size_t i = 0; i < sizeof(prg_rom); i++) {
        prg_rom[i] = (uint8_t)(i & 0xFF);
    }

    cartridge = (Cartridge){0};
    cartridge.mapper = 0;
    cartridge.prg_rom = prg_rom;
    cartridge.prg_rom_size = sizeof(prg_rom);

    bus_init(&bus);
    bus.cartridge = &cartridge;

    /* Primeiro endereço */
    assert(bus_read(&bus, 0x8000) == prg_rom[0]);

    /* Endereço intermediário */
    assert(bus_read(&bus, 0x9000) == prg_rom[0x1000]);

    /* Último endereço dos primeiros 16 KB */
    assert(bus_read(&bus, 0xBFFF) == prg_rom[0x3FFF]);

    /* O segundo bloco deve espelhar o primeiro */
    assert(bus_read(&bus, 0xC000) == prg_rom[0]);
    assert(bus_read(&bus, 0xD000) == prg_rom[0x1000]);
    assert(bus_read(&bus, 0xFFFF) == prg_rom[0x3FFF]);

    printf("[OK] Espelhamento da PRG ROM de 16 KB\n");
}

/* Testa o mapeamento de uma PRG ROM de 32 KB */
static void test_cartridge_prg_32k(void) {
    Bus bus;
    Cartridge cartridge;

    uint8_t prg_rom[32768];

    for (size_t i = 0; i < sizeof(prg_rom); i++) {
        prg_rom[i] = (uint8_t)((i >> 8) & 0xFF);
    }

    cartridge = (Cartridge){0};
    cartridge.mapper = 0;
    cartridge.prg_rom = prg_rom;
    cartridge.prg_rom_size = sizeof(prg_rom);

    bus_init(&bus);
    bus.cartridge = &cartridge;

    assert(bus_read(&bus, 0x8000) == prg_rom[0]);
    assert(bus_read(&bus, 0x9000) == prg_rom[0x1000]);

    /* Verifica que o segundo bloco é diferente */
    assert(bus_read(&bus, 0xC000) == prg_rom[0x4000]);
    assert(bus_read(&bus, 0xFFFF) == prg_rom[0x7FFF]);

    printf("[OK] Mapeamento da PRG ROM de 32 KB\n");
}

/* A PRG ROM não pode ser modificada por escritas */
static void test_cartridge_prg_read_only(void) {
    Bus bus;
    Cartridge cartridge;

    uint8_t prg_rom[32768] = {0};

    prg_rom[0] = 0xA9;

    cartridge = (Cartridge){0};
    cartridge.mapper = 0;
    cartridge.prg_rom = prg_rom;
    cartridge.prg_rom_size = sizeof(prg_rom);

    bus_init(&bus);
    bus.cartridge = &cartridge;

    bus_write(&bus, 0x8000, 0x55);

    assert(prg_rom[0] == 0xA9);
    assert(bus_read(&bus, 0x8000) == 0xA9);

    printf("[OK] PRG ROM protegida contra escrita\n");
}

/* Testa leitura sem cartucho conectado */
static void test_bus_without_cartridge(void) {
    Bus bus;

    bus_init(&bus);

    bus.open_bus = 0x42;

    assert(bus_read(&bus, 0x8000) == 0x42);
    assert(bus_read(&bus, 0xFFFF) == 0x42);

    printf("[OK] Leitura sem Cartridge conectado\n");
}

/* Testa a decodificação do mapa de memória */
static void test_bus_address_decoder(void) {

    assert(bus_decode_address(0x0000) == BUS_REGION_RAM);
    assert(bus_decode_address(0x1FFF) == BUS_REGION_RAM);

    assert(bus_decode_address(0x2000) == BUS_REGION_PPU);
    assert(bus_decode_address(0x3FFF) == BUS_REGION_PPU);

    assert(bus_decode_address(0x4000) == BUS_REGION_APU_IO);
    assert(bus_decode_address(0x4017) == BUS_REGION_APU_IO);

    assert(bus_decode_address(0x4018) == BUS_REGION_APU_TEST);
    assert(bus_decode_address(0x401F) == BUS_REGION_APU_TEST);

    assert(bus_decode_address(0x4020) == BUS_REGION_EXPANSION);
    assert(bus_decode_address(0x5FFF) == BUS_REGION_EXPANSION);

    assert(bus_decode_address(0x6000) == BUS_REGION_CARTRIDGE_RAM);
    assert(bus_decode_address(0x7FFF) == BUS_REGION_CARTRIDGE_RAM);

    assert(bus_decode_address(0x8000) == BUS_REGION_CARTRIDGE_PRG);
    assert(bus_decode_address(0xFFFF) == BUS_REGION_CARTRIDGE_PRG);

    /* Fronteiras entre regiões */
    assert(bus_decode_address(0x1FFF) == BUS_REGION_RAM);
    assert(bus_decode_address(0x2000) == BUS_REGION_PPU);

    assert(bus_decode_address(0x3FFF) == BUS_REGION_PPU);
    assert(bus_decode_address(0x4000) == BUS_REGION_APU_IO);

    assert(bus_decode_address(0x4017) == BUS_REGION_APU_IO);
    assert(bus_decode_address(0x4018) == BUS_REGION_APU_TEST);

    assert(bus_decode_address(0x401F) == BUS_REGION_APU_TEST);
    assert(bus_decode_address(0x4020) == BUS_REGION_EXPANSION);

    assert(bus_decode_address(0x5FFF) == BUS_REGION_EXPANSION);
    assert(bus_decode_address(0x6000) == BUS_REGION_CARTRIDGE_RAM);

    assert(bus_decode_address(0x7FFF) == BUS_REGION_CARTRIDGE_RAM);
    assert(bus_decode_address(0x8000) == BUS_REGION_CARTRIDGE_PRG);

    printf("[OK] Limites e decodificacao do mapa de memoria\n");
}


/* Testa leitura e escrita da PRG RAM */
static void test_cartridge_prg_ram(void) {
    Bus bus;
    Cartridge cartridge;

    uint8_t prg_ram[8192] = {0};

    cartridge = (Cartridge){0};
    cartridge.mapper = 0;
    cartridge.prg_ram = prg_ram;
    cartridge.prg_ram_size = sizeof(prg_ram);

    bus_init(&bus);
    bus.cartridge = &cartridge;

    /* Escrita e leitura no primeiro endereço */
    bus_write(&bus, 0x6000, 0x42);
    assert(bus_read(&bus, 0x6000) == 0x42);

    /* Endereço intermediário */
    bus_write(&bus, 0x7000, 0x55);
    assert(bus_read(&bus, 0x7000) == 0x55);

    /* Último endereço da PRG RAM */
    bus_write(&bus, 0x7FFF, 0xAB);
    assert(bus_read(&bus, 0x7FFF) == 0xAB);

    /* Confirma que a memória foi realmente modificada */
    assert(prg_ram[0] == 0x42);
    assert(prg_ram[0x1000] == 0x55);
    assert(prg_ram[0x1FFF] == 0xAB);

    printf("[OK] Leitura e escrita da PRG RAM\n");
}

/* Testa acesso à PRG RAM sem memória conectada */
static void test_cartridge_without_prg_ram(void) {
    Bus bus;
    Cartridge cartridge;

    cartridge = (Cartridge){0};
    cartridge.mapper = 0;

    bus_init(&bus);
    bus.cartridge = &cartridge;

    bus.open_bus = 0x42;

    assert(bus_read(&bus, 0x6000) == 0x42);
    assert(bus_read(&bus, 0x7FFF) == 0x42);

    printf("[OK] Leitura sem PRG RAM\n");
}

/* Testa rejeição de tamanho de PRG RAM não suportado pelo BUS */
static void test_cartridge_invalid_prg_ram_size(void) {
    Bus bus;
    Cartridge cartridge;

    uint8_t prg_ram[4096] = {0};

    cartridge = (Cartridge){0};
    cartridge.mapper = 0;
    cartridge.prg_ram = prg_ram;
    cartridge.prg_ram_size = sizeof(prg_ram);

    bus_init(&bus);
    bus.cartridge = &cartridge;

    bus.open_bus = 0x37;

    assert(bus_read(&bus, 0x6000) == 0x37);

    bus_write(&bus, 0x6000, 0x99);

    /* A escrita não deve alterar a RAM não suportada */
    assert(prg_ram[0] == 0);

    printf("[OK] Protecao contra tamanho de PRG RAM nao suportado\n");
}

static void test_bus_ppu_integration(void) {
    Bus bus;
    PPU ppu;

    bus_init(&bus);
    ppu_init(&ppu);

    /* Conecta a PPU ao BUS */
    bus.ppu = &ppu;

    /* Escreve no registrador PPUCTRL */
    bus_write(&bus, 0x2000, 0x03);

    assert(ppu.control == 0x03);

    /* Verifica o espelhamento dos registradores */
    bus_write(&bus, 0x2008, 0x05);

    assert(ppu.control == 0x05);

    /* Escreve no registrador PPUMASK */
    bus_write(&bus, 0x2001, 0x1E);

    assert(ppu.mask == 0x1E);

    printf("[OK] Integracao BUS + PPU\n");
}


/* Testa a integração entre CPU, BUS e PPU */
static void test_cpu_bus_ppu_integration(void) {
    CPU cpu;
    Bus bus;
    PPU ppu;

    cpu_init(&cpu);
    bus_init(&bus);
    ppu_init(&ppu);

    /* Conecta os componentes */
    cpu.bus = &bus;
    bus.ppu = &ppu;

    /*
     * Programa:
     * LDA #$03
     * STA $2000
     */
    bus_write(&bus, 0x0600, 0xA9);
    bus_write(&bus, 0x0601, 0x03);

    bus_write(&bus, 0x0602, 0x8D);
    bus_write(&bus, 0x0603, 0x00);
    bus_write(&bus, 0x0604, 0x20);

    cpu.pc = 0x0600;

    /* Executa LDA */
    cpu_step(&cpu);

    assert(cpu.a == 0x03);
    assert(cpu.pc == 0x0602);

    /* Executa STA */
    cpu_step(&cpu);

    assert(ppu.control == 0x03);
    assert(cpu.pc == 0x0605);
    assert(cpu.cycles == 6);

    printf("[OK] Integracao CPU + BUS + PPU\n");
}


/* Testa a leitura serial do controle 1 pelo endereço $4016 */
static void test_controller_1_bus(void) {
    Bus bus;

    bus_init(&bus);

    controller_set_button(&bus.controllers[0], CONTROLLER_A, true);
    controller_set_button(&bus.controllers[0], CONTROLLER_SELECT, true);
    controller_set_button(&bus.controllers[0], CONTROLLER_UP, true);
    controller_set_button(&bus.controllers[0], CONTROLLER_RIGHT, true);

    bus_write(&bus, 0x4016, 1);
    bus_write(&bus, 0x4016, 0);

    const uint8_t expected[8] = {
        1, 0, 1, 0, 1, 0, 0, 1
    };

    for (int i = 0; i < 8; i++) {
        assert(bus_read(&bus, 0x4016) == expected[i]);
    }

    assert(bus_read(&bus, 0x4016) == 1);

    printf("[OK] Controle 1 integrado ao BUS ($4016)\n");
}

/* Testa a leitura serial do controle 2 pelo endereço $4017 */
static void test_controller_2_bus(void) {
    Bus bus;

    bus_init(&bus);

    controller_set_button(&bus.controllers[1], CONTROLLER_B, true);
    controller_set_button(&bus.controllers[1], CONTROLLER_START, true);
    controller_set_button(&bus.controllers[1], CONTROLLER_DOWN, true);
    controller_set_button(&bus.controllers[1], CONTROLLER_LEFT, true);

    bus_write(&bus, 0x4016, 1);
    bus_write(&bus, 0x4016, 0);

    const uint8_t expected[8] = {
        0, 1, 0, 1, 0, 1, 1, 0
    };

    for (int i = 0; i < 8; i++) {
        assert(bus_read(&bus, 0x4017) == expected[i]);
    }

    assert(bus_read(&bus, 0x4017) == 1);

    printf("[OK] Controle 2 integrado ao BUS ($4017)\n");
}

/* Verifica que os controles funcionam independentemente */
static void test_controllers_independent(void) {
    Bus bus;

    bus_init(&bus);

    controller_set_button(&bus.controllers[0], CONTROLLER_A, true);
    controller_set_button(&bus.controllers[1], CONTROLLER_B, true);

    bus_write(&bus, 0x4016, 1);
    bus_write(&bus, 0x4016, 0);

    /* Alterna as leituras dos dois controles */
    assert(bus_read(&bus, 0x4016) == 1);
    assert(bus_read(&bus, 0x4017) == 0);

    assert(bus_read(&bus, 0x4016) == 0);
    assert(bus_read(&bus, 0x4017) == 1);

    printf("[OK] Independencia entre os dois controles\n");
}

/* Verifica a preservação dos bits superiores do open bus */
static void test_controller_open_bus(void) {
    Bus bus;

    bus_init(&bus);

    controller_set_button(&bus.controllers[0], CONTROLLER_A, true);

    bus_write(&bus, 0x4016, 1);
    bus_write(&bus, 0x4016, 0);

    bus.open_bus = 0xE0;

    assert(bus_read(&bus, 0x4016) == 0xE1);

    printf("[OK] Preservacao dos bits superiores do open bus\n");
}


int main(void) {
    Bus bus;

    bus_init(&bus);

    /* RAM */
    bus_write(&bus, 0x0000, 0x42);
    assert(bus_read(&bus, 0x0000) == 0x42);

    /* Espelhamento da RAM */
    assert(bus_read(&bus, 0x0800) == 0x42);
    assert(bus_read(&bus, 0x1000) == 0x42);
    assert(bus_read(&bus, 0x1800) == 0x42);

    bus_write(&bus, 0x0800, 0x99);
    assert(bus_read(&bus, 0x0000) == 0x99);

    /* Limites da RAM */
    bus_write(&bus, 0x07FF, 0xAB);
    assert(bus_read(&bus, 0x07FF) == 0xAB);
    assert(bus_read(&bus, 0x0FFF) == 0xAB);

    printf("[OK] Leitura e escrita da RAM\n");
    printf("[OK] Espelhamento da RAM\n");
    printf("[OK] Escrita atraves do espelhamento\n");
    printf("[OK] Limites da RAM\n");

    test_cpu_bus_integration();
    test_bus_address_decoder();

    test_cartridge_prg_16k();
    test_cartridge_prg_32k();
    test_cartridge_prg_read_only();
    test_bus_without_cartridge();
    test_cpu_cartridge_integration();
    test_cartridge_prg_ram();
    test_cartridge_without_prg_ram();
    test_cartridge_invalid_prg_ram_size();
    test_bus_ppu_integration();
    test_cpu_bus_ppu_integration();
    test_controller_1_bus();
    test_controller_2_bus();
    test_controllers_independent();
    test_controller_open_bus();

    printf("\nTodos os testes do BUS passaram!\n");

    return 0;
}
