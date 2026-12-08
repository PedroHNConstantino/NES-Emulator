
#include "nes.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define TEST_ROM "roms/Super Mario Bros. (World).zip"

static void test_nes_initialization(void) {
    Nes nes;

    nes_init(&nes);

    assert(nes.cpu.bus == &nes.bus);
    assert(nes.bus.ppu == &nes.ppu);
    assert(nes.bus.cartridge == NULL);
    assert(nes.ppu.cartridge == NULL);
    assert(!nes.cartridge_loaded);

    printf("[OK] Inicializacao e conexao dos componentes\n");

    nes_free(&nes);
}

static void test_nes_load_rom(void) {
    Nes nes;
    char error[256] = {0};

    nes_init(&nes);

    int result = nes_load_rom(
        &nes,
        TEST_ROM,
        error,
        sizeof(error)
    );

    if (result != 0) {
        fprintf(stderr, "Erro ao carregar ROM: %s\n", error);
    }

    assert(result == 0);
    assert(nes.cartridge_loaded);

    assert(nes.bus.cartridge == &nes.cartridge);
    assert(nes.ppu.cartridge == &nes.cartridge);

    assert(nes.cartridge.prg_rom != NULL);
    assert(nes.cartridge.chr_memory != NULL);

    assert(nes.cartridge.mapper == 0);

    printf("[OK] Carregamento e conexao do Cartridge\n");

    nes_free(&nes);
}

static void test_nes_free(void) {
    Nes nes;
    char error[256] = {0};

    nes_init(&nes);

    assert(nes_load_rom(
        &nes,
        TEST_ROM,
        error,
        sizeof(error)
    ) == 0);

    nes_free(&nes);

    assert(!nes.cartridge_loaded);
    assert(nes.cartridge.prg_rom == NULL);
    assert(nes.cartridge.prg_ram == NULL);
    assert(nes.cartridge.chr_memory == NULL);

    assert(nes.bus.cartridge == NULL);
    assert(nes.ppu.cartridge == NULL);

    printf("[OK] Liberacao dos recursos do NES\n");
}


static void test_nes_step(void) {
    Nes nes;
    char error[256] = {0};

    nes_init(&nes);

    assert(nes_load_rom(
        &nes,
        TEST_ROM,
        error,
        sizeof(error)
    ) == 0);

    uint64_t cycles_before = nes.cpu.cycles;

    nes_step(&nes);

    uint64_t elapsed_cycles =
        nes.cpu.cycles - cycles_before;

    assert(elapsed_cycles > 0);

    /* Cada ciclo da CPU corresponde a três dots da PPU */
    uint64_t total_dots = elapsed_cycles * 3;

    assert(nes.ppu.dot == total_dots % 341);
    assert(nes.ppu.scanline == (total_dots / 341) % 262);
    assert(nes.ppu.frame == total_dots / (341 * 262));

    printf("[OK] Execucao e sincronizacao entre CPU e PPU\n");

    nes_free(&nes);
}

static void test_nes_nmi_transfer(void) {
    Nes nes;
    char error[256] = {0};

    nes_init(&nes);

    assert(nes_load_rom(
        &nes,
        TEST_ROM,
        error,
        sizeof(error)
    ) == 0);

    /* Simula uma NMI solicitada pela PPU */
    nes.ppu.nmi_pending = true;

    nes_step(&nes);

    assert(nes.cpu.nmi_pending == true);
    assert(nes.ppu.nmi_pending == false);

    printf("[OK] Transferencia de NMI da PPU para a CPU\n");

    nes_free(&nes);
}


int main(void) {
    printf("=== NES Emulator - System Tests ===\n\n");

    test_nes_initialization();
    test_nes_load_rom();
    test_nes_free();
    test_nes_step();
    test_nes_nmi_transfer();

    printf("\nTodos os testes do sistema NES passaram!\n");

    return 0;
}
