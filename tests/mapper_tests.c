
#include "mapper.h"
#include "cartridge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* ============================================================
 * CONSTANTES DOS TESTES EXISTENTES
 * ============================================================ */

#define PRG_BANK_SIZE 0x4000
#define PRG_BANK_COUNT 3
#define PRG_ROM_SIZE (PRG_BANK_SIZE * PRG_BANK_COUNT)
#define PRG_RAM_SIZE 0x2000
#define CHR_RAM_SIZE 0x2000

#define TEST_PRG_SIZE 0x8000
#define TEST_CHR_SIZE 0x2000
#define TEST_HEADER_SIZE 16
#define TEST_ROM_SIZE (TEST_HEADER_SIZE + TEST_PRG_SIZE + TEST_CHR_SIZE)

/* ============================================================
 * CONSTANTES DOS TESTES MMC1
 * ============================================================ */

#define MMC1_TEST_PRG_BANK_SIZE 0x4000
#define MMC1_TEST_PRG_BANK_COUNT 4
#define MMC1_TEST_PRG_SIZE \
    (MMC1_TEST_PRG_BANK_SIZE * MMC1_TEST_PRG_BANK_COUNT)

#define MMC1_TEST_CHR_BANK_SIZE 0x1000
#define MMC1_TEST_CHR_BANK_COUNT 4
#define MMC1_TEST_CHR_SIZE \
    (MMC1_TEST_CHR_BANK_SIZE * MMC1_TEST_CHR_BANK_COUNT)

/* ============================================================
 * MEMÓRIA DOS TESTES
 * ============================================================ */

static uint8_t prg_rom[PRG_ROM_SIZE];
static uint8_t prg_ram[PRG_RAM_SIZE];
static uint8_t chr_ram[CHR_RAM_SIZE];

static Cartridge cartridge;

/* Memórias específicas do MMC1. */
static uint8_t mmc1_prg_rom[MMC1_TEST_PRG_SIZE];
static uint8_t mmc1_prg_ram[PRG_RAM_SIZE];
static uint8_t mmc1_chr_memory[MMC1_TEST_CHR_SIZE];

static Cartridge mmc1_cartridge;

/* ============================================================
 * FUNÇÕES AUXILIARES DO MMC1
 * ============================================================ */

static void setup_mapper_1(void) {
    memset(mmc1_prg_rom, 0, sizeof(mmc1_prg_rom));
    memset(mmc1_prg_ram, 0, sizeof(mmc1_prg_ram));
    memset(mmc1_chr_memory, 0, sizeof(mmc1_chr_memory));

    /* Cada banco PRG possui um identificador diferente. */
    memset(&mmc1_prg_rom[0 * MMC1_TEST_PRG_BANK_SIZE],
           0x10, MMC1_TEST_PRG_BANK_SIZE);

    memset(&mmc1_prg_rom[1 * MMC1_TEST_PRG_BANK_SIZE],
           0x20, MMC1_TEST_PRG_BANK_SIZE);

    memset(&mmc1_prg_rom[2 * MMC1_TEST_PRG_BANK_SIZE],
           0x30, MMC1_TEST_PRG_BANK_SIZE);

    memset(&mmc1_prg_rom[3 * MMC1_TEST_PRG_BANK_SIZE],
           0x40, MMC1_TEST_PRG_BANK_SIZE);

    /* Cada banco CHR também possui um identificador. */
    memset(&mmc1_chr_memory[0 * MMC1_TEST_CHR_BANK_SIZE],
           0xA0, MMC1_TEST_CHR_BANK_SIZE);

    memset(&mmc1_chr_memory[1 * MMC1_TEST_CHR_BANK_SIZE],
           0xB0, MMC1_TEST_CHR_BANK_SIZE);

    memset(&mmc1_chr_memory[2 * MMC1_TEST_CHR_BANK_SIZE],
           0xC0, MMC1_TEST_CHR_BANK_SIZE);

    memset(&mmc1_chr_memory[3 * MMC1_TEST_CHR_BANK_SIZE],
           0xD0, MMC1_TEST_CHR_BANK_SIZE);

    mmc1_cartridge = (Cartridge){0};

    mmc1_cartridge.mapper = 1;

    mmc1_cartridge.prg_rom = mmc1_prg_rom;
    mmc1_cartridge.prg_rom_size = sizeof(mmc1_prg_rom);

    mmc1_cartridge.prg_ram = mmc1_prg_ram;
    mmc1_cartridge.prg_ram_size = sizeof(mmc1_prg_ram);

    mmc1_cartridge.chr_memory = mmc1_chr_memory;
    mmc1_cartridge.chr_memory_size = sizeof(mmc1_chr_memory);
    mmc1_cartridge.chr_is_ram = false;

    mmc1_cartridge.mmc1_shift_register = 0x10;
    mmc1_cartridge.mmc1_control = 0x0C;

    mmc1_cartridge.mmc1_chr_bank0 = 0;
    mmc1_cartridge.mmc1_chr_bank1 = 0;
    mmc1_cartridge.mmc1_prg_bank = 0;

    mmc1_cartridge.mirroring = MIRROR_HORIZONTAL;
}

/*
 * O MMC1 recebe os cinco bits individualmente.
 * A implementação atual recebe os bits menos significativos
 * primeiro.
 */
static void mmc1_write_register(
    uint16_t address,
    uint8_t value
) {
    for (unsigned int bit = 0; bit < 5; bit++) {
        uint8_t serial_bit = (value >> bit) & 1;

        assert(mapper_cpu_write(
            &mmc1_cartridge,
            address,
            serial_bit
        ));
    }
}

static uint8_t mmc1_read_cpu(uint16_t address) {
    uint8_t value = 0;

    assert(mapper_cpu_read(
        &mmc1_cartridge,
        address,
        &value
    ));

    return value;
}

static uint8_t mmc1_read_ppu(uint16_t address) {
    uint8_t value = 0;

    assert(mapper_ppu_read(
        &mmc1_cartridge,
        address,
        &value
    ));

    return value;
}

/* ============================================================
 * TESTES DIRETOS DO MAPPER 2
 * ============================================================ */

static void setup_mapper_2(void) {
    memset(prg_rom, 0, sizeof(prg_rom));
    memset(prg_ram, 0, sizeof(prg_ram));
    memset(chr_ram, 0, sizeof(chr_ram));

    memset(&prg_rom[0 * PRG_BANK_SIZE], 0x10, PRG_BANK_SIZE);
    memset(&prg_rom[1 * PRG_BANK_SIZE], 0x20, PRG_BANK_SIZE);
    memset(&prg_rom[2 * PRG_BANK_SIZE], 0x30, PRG_BANK_SIZE);

    cartridge = (Cartridge){0};

    cartridge.mapper = 2;

    cartridge.prg_rom = prg_rom;
    cartridge.prg_rom_size = sizeof(prg_rom);

    cartridge.prg_ram = prg_ram;
    cartridge.prg_ram_size = sizeof(prg_ram);

    cartridge.chr_memory = chr_ram;
    cartridge.chr_memory_size = sizeof(chr_ram);
    cartridge.chr_is_ram = true;

    cartridge.mapper_bank_select = 0;
}

static uint8_t read_cpu(uint16_t address) {
    uint8_t value = 0;

    assert(mapper_cpu_read(&cartridge, address, &value));

    return value;
}

static uint8_t read_ppu(uint16_t address) {
    uint8_t value = 0;

    assert(mapper_ppu_read(&cartridge, address, &value));

    return value;
}

static void test_initial_bank(void) {
    assert(read_cpu(0x8000) == 0x10);
    assert(read_cpu(0xBFFF) == 0x10);

    printf("[OK] Mapper 2: banco inicial\n");
}

static void test_fixed_last_bank(void) {
    assert(read_cpu(0xC000) == 0x30);
    assert(read_cpu(0xFFFF) == 0x30);

    printf("[OK] Mapper 2: banco final fixo\n");
}

static void test_bank_switching(void) {
    mapper_cpu_write(&cartridge, 0x8000, 1);

    assert(read_cpu(0x8000) == 0x20);
    assert(read_cpu(0xBFFF) == 0x20);
    assert(read_cpu(0xC000) == 0x30);

    mapper_cpu_write(&cartridge, 0x8000, 2);

    assert(read_cpu(0x8000) == 0x30);
    assert(read_cpu(0xBFFF) == 0x30);

    printf("[OK] Mapper 2: troca de bancos\n");
}

static void test_prg_ram(void) {
    mapper_cpu_write(&cartridge, 0x6000, 0xAB);

    assert(read_cpu(0x6000) == 0xAB);

    mapper_cpu_write(&cartridge, 0x7FFF, 0xCD);

    assert(read_cpu(0x7FFF) == 0xCD);

    printf("[OK] Mapper 2: PRG-RAM\n");
}

static void test_chr_ram(void) {
    mapper_ppu_write(&cartridge, 0x0000, 0x55);
    mapper_ppu_write(&cartridge, 0x1FFF, 0xAA);

    assert(read_ppu(0x0000) == 0x55);
    assert(read_ppu(0x1FFF) == 0xAA);

    printf("[OK] Mapper 2: CHR-RAM\n");
}

/* ============================================================
 * TESTES MMC1: REGISTRADOR SERIAL
 * ============================================================ */

static void test_mmc1_serial_register(void) {
    setup_mapper_1();

    /*
     * Configura modo PRG 3 e espelhamento horizontal:
     * control = 0x0F.
     */
    mmc1_write_register(0x8000, 0x0F);

    assert(mmc1_cartridge.mmc1_control == 0x0F);
    assert(mmc1_cartridge.mmc1_shift_register == 0x10);

    printf("[OK] MMC1: escrita serial de cinco bits\n");
}

static void test_mmc1_serial_reset(void) {
    setup_mapper_1();

    /* Inicia uma escrita incompleta. */
    assert(mapper_cpu_write(&mmc1_cartridge, 0x8000, 1));
    assert(mapper_cpu_write(&mmc1_cartridge, 0x8000, 0));

    /* Reinicia o registrador usando o bit 7. */
    assert(mapper_cpu_write(&mmc1_cartridge, 0x8000, 0x80));

    assert(mmc1_cartridge.mmc1_shift_register == 0x10);

    /* O reset força os bits de modo PRG para 1. */
    assert((mmc1_cartridge.mmc1_control & 0x0C) == 0x0C);

    printf("[OK] MMC1: reset do registrador serial\n");
}

/* ============================================================
 * TESTES MMC1: MODOS PRG
 * ============================================================ */

static void test_mmc1_prg_mode_0(void) {
    setup_mapper_1();

    /* Modo 0: par de bancos alinhado de 32 KB. */
    mmc1_write_register(0x8000, 0x00);
    mmc1_write_register(0xE000, 0x03);

    assert(mmc1_read_cpu(0x8000) == 0x30);
    assert(mmc1_read_cpu(0xC000) == 0x40);

    printf("[OK] MMC1: modo PRG 0 (32 KB)\n");
}

static void test_mmc1_prg_mode_1(void) {
    setup_mapper_1();

    /* Modo 1: também utiliza um par de 32 KB. */
    mmc1_write_register(0x8000, 0x04);
    mmc1_write_register(0xE000, 0x02);

    assert(mmc1_read_cpu(0x8000) == 0x30);
    assert(mmc1_read_cpu(0xC000) == 0x40);

    printf("[OK] MMC1: modo PRG 1 (32 KB)\n");
}

static void test_mmc1_prg_mode_2(void) {
    setup_mapper_1();

    /* Modo 2: primeiro banco fixo, segundo selecionável. */
    mmc1_write_register(0x8000, 0x08);
    mmc1_write_register(0xE000, 0x02);

    assert(mmc1_read_cpu(0x8000) == 0x10);
    assert(mmc1_read_cpu(0xC000) == 0x30);

    printf("[OK] MMC1: modo PRG 2 (primeiro banco fixo)\n");
}

static void test_mmc1_prg_mode_3(void) {
    setup_mapper_1();

    /* Modo 3: primeiro selecionável, último fixo. */
    mmc1_write_register(0x8000, 0x0C);
    mmc1_write_register(0xE000, 0x01);

    assert(mmc1_read_cpu(0x8000) == 0x20);
    assert(mmc1_read_cpu(0xC000) == 0x40);

    printf("[OK] MMC1: modo PRG 3 (último banco fixo)\n");
}

/* ============================================================
 * TESTES MMC1: MODOS CHR
 * ============================================================ */

static void test_mmc1_chr_mode_8kb(void) {
    setup_mapper_1();

    /* Bit 4 = 0: modo CHR de 8 KB. */
    mmc1_write_register(0x8000, 0x0C);

    /* Seleciona o par alinhado de bancos 2 e 3. */
    mmc1_write_register(0xA000, 0x02);

    assert(mmc1_read_ppu(0x0000) == 0xC0);
    assert(mmc1_read_ppu(0x0FFF) == 0xC0);

    assert(mmc1_read_ppu(0x1000) == 0xD0);
    assert(mmc1_read_ppu(0x1FFF) == 0xD0);

    printf("[OK] MMC1: modo CHR de 8 KB\n");
}

static void test_mmc1_chr_mode_4kb(void) {
    setup_mapper_1();

    /* Bit 4 = 1: modo CHR de 4 KB. */
    mmc1_write_register(0x8000, 0x1C);

    mmc1_write_register(0xA000, 0x01);
    mmc1_write_register(0xC000, 0x03);

    assert(mmc1_read_ppu(0x0000) == 0xB0);
    assert(mmc1_read_ppu(0x0FFF) == 0xB0);

    assert(mmc1_read_ppu(0x1000) == 0xD0);
    assert(mmc1_read_ppu(0x1FFF) == 0xD0);

    printf("[OK] MMC1: modo CHR de 4 KB\n");
}

static void test_mmc1_chr_rom_write_protection(void) {
    setup_mapper_1();

    /* CHR-ROM não deve aceitar escrita. */
    assert(!mapper_ppu_write(
        &mmc1_cartridge,
        0x0000,
        0x55
    ));

    assert(mmc1_read_ppu(0x0000) == 0xA0);

    printf("[OK] MMC1: proteção contra escrita em CHR-ROM\n");
}

static void test_mmc1_chr_ram_write(void) {
    setup_mapper_1();

    mmc1_cartridge.chr_is_ram = true;

    mmc1_write_register(0x8000, 0x1C);
    mmc1_write_register(0xA000, 0x01);

    assert(mapper_ppu_write(
        &mmc1_cartridge,
        0x0000,
        0x55
    ));

    assert(mmc1_read_ppu(0x0000) == 0x55);

    printf("[OK] MMC1: escrita em CHR-RAM\n");
}

/* ============================================================
 * TESTES MMC1: PRG-RAM
 * ============================================================ */

static void test_mmc1_prg_ram_enabled(void) {
    setup_mapper_1();

    assert(mapper_cpu_write(
        &mmc1_cartridge,
        0x6000,
        0xAB
    ));

    assert(mmc1_read_cpu(0x6000) == 0xAB);

    assert(mapper_cpu_write(
        &mmc1_cartridge,
        0x7FFF,
        0xCD
    ));

    assert(mmc1_read_cpu(0x7FFF) == 0xCD);

    printf("[OK] MMC1: PRG-RAM habilitada\n");
}

static void test_mmc1_prg_ram_disabled(void) {
    setup_mapper_1();

    /* Bit 4 do registrador PRG desabilita a PRG-RAM. */
    mmc1_write_register(0xE000, 0x10);

    assert(!mapper_cpu_read(
        &mmc1_cartridge,
        0x6000,
        &(uint8_t){0}
    ));

    assert(!mapper_cpu_write(
        &mmc1_cartridge,
        0x6000,
        0xAA
    ));

    printf("[OK] MMC1: PRG-RAM desabilitada\n");
}

/* ============================================================
 * TESTES MMC1: ESPELHAMENTO
 * ============================================================ */

static void test_mmc1_mirroring(void) {
    setup_mapper_1();

    mmc1_write_register(0x8000, 0x0C);
    assert(mapper_get_mirroring(&mmc1_cartridge)
           == MIRROR_SINGLE_SCREEN_LOWER);

    mmc1_write_register(0x8000, 0x0D);
    assert(mapper_get_mirroring(&mmc1_cartridge)
           == MIRROR_SINGLE_SCREEN_UPPER);

    mmc1_write_register(0x8000, 0x0E);
    assert(mapper_get_mirroring(&mmc1_cartridge)
           == MIRROR_VERTICAL);

    mmc1_write_register(0x8000, 0x0F);
    assert(mapper_get_mirroring(&mmc1_cartridge)
           == MIRROR_HORIZONTAL);

    printf("[OK] MMC1: quatro modos de espelhamento\n");
}

static void test_mmc1_four_screen_mirroring(void) {
    setup_mapper_1();

    mmc1_cartridge.mirroring = MIRROR_FOUR_SCREEN;

    mmc1_write_register(0x8000, 0x0C);

    assert(mapper_get_mirroring(&mmc1_cartridge)
           == MIRROR_FOUR_SCREEN);

    printf("[OK] MMC1: preservação do espelhamento four-screen\n");
}

/* ============================================================
 * TESTES DE ENTRADA DE ROM SIMULADA
 * ============================================================ */

static void test_simulated_rom(
    const char *test_name,
    int nes2,
    uint16_t mapper
) {
    uint8_t rom_data[TEST_ROM_SIZE] = {0};

    rom_data[0] = 'N';
    rom_data[1] = 'E';
    rom_data[2] = 'S';
    rom_data[3] = 0x1A;

    rom_data[4] = 2;
    rom_data[5] = 1;

    rom_data[6] = (uint8_t)((mapper & 0x0F) << 4);

    if (nes2) {
        rom_data[7] = 0x08;
        rom_data[10] = 0x07;
    } else {
        rom_data[8] = 0;
    }

    uint8_t *prg_data = rom_data + TEST_HEADER_SIZE;

    memset(prg_data, 0x10, PRG_BANK_SIZE);
    memset(prg_data + PRG_BANK_SIZE, 0x20, PRG_BANK_SIZE);

    uint8_t *chr_data = prg_data + TEST_PRG_SIZE;

    memset(chr_data, 0xA5, TEST_CHR_SIZE);

    RomImage image = {
        .data = rom_data,
        .size = sizeof(rom_data)
    };

    Cartridge loaded_cartridge = {0};
    char error[256] = {0};

    int result = cartridge_load(
        &image,
        &loaded_cartridge,
        error,
        sizeof(error)
    );

    if (result != 0) {
        printf("[ERRO] %s: %s\n", test_name, error);
    }

    assert(result == 0);

    assert(loaded_cartridge.mapper == mapper);
    assert(loaded_cartridge.nes2_format == (nes2 != 0));

    assert(loaded_cartridge.prg_rom != NULL);
    assert(loaded_cartridge.prg_rom_size == TEST_PRG_SIZE);

    assert(loaded_cartridge.chr_memory != NULL);
    assert(loaded_cartridge.chr_memory_size == TEST_CHR_SIZE);
    assert(loaded_cartridge.chr_is_ram == false);

    assert(loaded_cartridge.prg_ram != NULL);
    assert(loaded_cartridge.prg_ram_size == PRG_RAM_SIZE);

    assert(loaded_cartridge.prg_rom[0] == 0x10);
    assert(loaded_cartridge.prg_rom[PRG_BANK_SIZE] == 0x20);
    assert(loaded_cartridge.prg_rom[TEST_PRG_SIZE - 1] == 0x20);

    assert(loaded_cartridge.chr_memory[0] == 0xA5);
    assert(loaded_cartridge.chr_memory[TEST_CHR_SIZE - 1] == 0xA5);

    uint8_t value = 0;

    assert(mapper_cpu_read(&loaded_cartridge, 0x8000, &value));
    assert(value == 0x10);

    assert(mapper_cpu_read(&loaded_cartridge, 0xC000, &value));
    assert(value == 0x20);

    assert(mapper_ppu_read(&loaded_cartridge, 0x0000, &value));
    assert(value == 0xA5);

    assert(mapper_ppu_read(&loaded_cartridge, 0x1FFF, &value));
    assert(value == 0xA5);

    if (mapper == 1) {
        assert(loaded_cartridge.mmc1_shift_register == 0x10);
        assert(loaded_cartridge.mmc1_control == 0x0C);
        assert(loaded_cartridge.mmc1_chr_bank0 == 0);
        assert(loaded_cartridge.mmc1_chr_bank1 == 0);
        assert(loaded_cartridge.mmc1_prg_bank == 0);
    }

    cartridge_free(&loaded_cartridge);

    assert(loaded_cartridge.prg_rom == NULL);
    assert(loaded_cartridge.prg_ram == NULL);
    assert(loaded_cartridge.chr_memory == NULL);

    printf("[OK] %s\n", test_name);
}

/* ============================================================
 * TESTES DE FORMATO iNES 1.0
 * ============================================================ */

static void test_ines_mapper_0(void) {
    test_simulated_rom("iNES 1.0: Mapper 0", 0, 0);
}

static void test_ines_mapper_1(void) {
    test_simulated_rom("iNES 1.0: Mapper 1", 0, 1);
}

static void test_ines_mapper_2(void) {
    test_simulated_rom("iNES 1.0: Mapper 2", 0, 2);
}

/* ============================================================
 * TESTES DE FORMATO NES 2.0
 * ============================================================ */

static void test_nes2_mapper_0(void) {
    test_simulated_rom("NES 2.0: Mapper 0", 1, 0);
}

static void test_nes2_mapper_1(void) {
    test_simulated_rom("NES 2.0: Mapper 1", 1, 1);
}

static void test_nes2_mapper_2(void) {
    test_simulated_rom("NES 2.0: Mapper 2", 1, 2);
}

/* ============================================================
 * MAIN
 * ============================================================ */

int main(void) {
    printf("=== NES Emulator - Mapper Tests ===\n\n");

    /* --------------------------------------------------------
     * Mapper 2
     * -------------------------------------------------------- */

    printf("=== Testes Mapper 2 ===\n\n");

    setup_mapper_2();

    test_initial_bank();
    test_fixed_last_bank();
    test_bank_switching();
    test_prg_ram();
    test_chr_ram();

    /* --------------------------------------------------------
     * MMC1
     * -------------------------------------------------------- */

    printf("\n=== Testes MMC1 (Mapper 1) ===\n\n");

    test_mmc1_serial_register();
    test_mmc1_serial_reset();

    test_mmc1_prg_mode_0();
    test_mmc1_prg_mode_1();
    test_mmc1_prg_mode_2();
    test_mmc1_prg_mode_3();

    test_mmc1_chr_mode_8kb();
    test_mmc1_chr_mode_4kb();
    test_mmc1_chr_rom_write_protection();
    test_mmc1_chr_ram_write();

    test_mmc1_prg_ram_enabled();
    test_mmc1_prg_ram_disabled();

    test_mmc1_mirroring();
    test_mmc1_four_screen_mirroring();

    /* --------------------------------------------------------
     * iNES 1.0
     * -------------------------------------------------------- */

    printf("\n=== Testes de entrada iNES 1.0 ===\n\n");

    test_ines_mapper_0();
    test_ines_mapper_1();
    test_ines_mapper_2();

    /* --------------------------------------------------------
     * NES 2.0
     * -------------------------------------------------------- */

    printf("\n=== Testes de entrada NES 2.0 ===\n\n");

    test_nes2_mapper_0();
    test_nes2_mapper_1();
    test_nes2_mapper_2();

    printf("\nTodos os testes de Mapper passaram!\n");

    return 0;
}
