
#include "cartridge.h"

#include <assert.h>
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>

#define ROM_DIRECTORY "roms"
#define TEST_PRG_RAM_SIZE 8192

static int is_zip(const char *name) {
    size_t len = strlen(name);

    if (len < 4) {
        return 0;
    }

    const char *ext = name + len - 4;

    return tolower((unsigned char)ext[0]) == '.' &&
           tolower((unsigned char)ext[1]) == 'z' &&
           tolower((unsigned char)ext[2]) == 'i' &&
           tolower((unsigned char)ext[3]) == 'p';
}

/*
 * Cria uma ROM NROM fictícia em memória.
 *
 * nes2:
 *   0 = iNES 1.0
 *   1 = NES 2.0
 *
 * ram_header:
 *   Para NES 2.0, representa o byte 10 do cabeçalho.
 */
static void test_prg_ram_configuration(
    const char *test_name,
    int nes2,
    unsigned char ram_header,
    size_t expected_ram_size,
    int expected_battery
) {
    unsigned char rom_data[16 + 16384 + 8192] = {0};

    /* Identificação NES */
    rom_data[0] = 'N';
    rom_data[1] = 'E';
    rom_data[2] = 'S';
    rom_data[3] = 0x1A;

    /* 16 KB de PRG ROM e 8 KB de CHR ROM */
    rom_data[4] = 1;
    rom_data[5] = 1;

    /* Cabeçalho NES 2.0, quando necessário */
    if (nes2) {
        rom_data[7] = 0x08;
        rom_data[10] = ram_header;
    } else {
        /* iNES 1.0: zero em header[8] significa 8 KB */
        rom_data[8] = 0;
    }

    RomImage image = {
        .data = rom_data,
        .size = sizeof(rom_data)
    };

    Cartridge cartridge = {0};
    char error[256] = {0};

    int result = cartridge_load(
        &image,
        &cartridge,
        error,
        sizeof(error)
    );

    if (result != 0) {
        printf("[ERRO] %s: %s\n", test_name, error);
    }

    assert(result == 0);

    assert(cartridge.prg_ram_size == expected_ram_size);

    if (expected_ram_size > 0) {
        assert(cartridge.prg_ram != NULL);

        /* Verifica se toda a RAM começa zerada */
        for (size_t i = 0; i < expected_ram_size; i++) {
            assert(cartridge.prg_ram[i] == 0);
        }

        /* Verifica leitura e escrita na memória */
        cartridge.prg_ram[0] = 0x42;
        cartridge.prg_ram[expected_ram_size - 1] = 0xAB;

        assert(cartridge.prg_ram[0] == 0x42);
        assert(cartridge.prg_ram[expected_ram_size - 1] == 0xAB);
    } else {
        assert(cartridge.prg_ram == NULL);
    }

    assert(cartridge.battery_backed == expected_battery);

    cartridge_free(&cartridge);

    assert(cartridge.prg_rom == NULL);
    assert(cartridge.prg_ram == NULL);
    assert(cartridge.chr_memory == NULL);
    assert(cartridge.prg_ram_size == 0);

    printf("[OK] %s\n", test_name);
}

/* Testa todos os cartuchos ZIP disponíveis */
static void test_all_supported_cartridges(void) {
    DIR *directory = opendir(ROM_DIRECTORY);

    assert(directory != NULL);

    struct dirent *entry;
    int supported_count = 0;

    while ((entry = readdir(directory)) != NULL) {
        if (!is_zip(entry->d_name)) {
            continue;
        }

        char path[1024];

        snprintf(path, sizeof(path), "%s/%s",
                 ROM_DIRECTORY, entry->d_name);

        RomImage image = {0};
        Cartridge cartridge = {0};
        char error[256] = {0};

        if (rom_loader_load(path, &image, error, sizeof(error)) != 0) {
            printf("[IGNORADO] %s: %s\n", entry->d_name, error);
            continue;
        }

        int result = cartridge_load(
            &image, &cartridge, error, sizeof(error)
        );

        if (result != 0) {
            printf("[IGNORADO] %s: %s\n", entry->d_name, error);
            rom_loader_free(&image);
            continue;
        }

        assert(cartridge.mapper == 0);
        assert(cartridge.prg_rom != NULL);
        assert(cartridge.prg_rom_size == 16384 ||
               cartridge.prg_rom_size == 32768);
        assert(cartridge.chr_memory != NULL);
        assert(cartridge.chr_memory_size == 8192);

        printf("[OK] Cartucho: %s\n", entry->d_name);
        printf("     Mapper: %u\n", cartridge.mapper);
        printf("     PRG: %zu bytes\n", cartridge.prg_rom_size);
        printf("     CHR: %zu bytes (%s)\n",
               cartridge.chr_memory_size,
               cartridge.chr_is_ram ? "RAM" : "ROM");

        if (cartridge.nes2_format) {
            printf("     Formato: NES 2.0\n");
        } else {
            printf("     Formato: iNES 1.0\n");
        }

        cartridge_free(&cartridge);
        rom_loader_free(&image);

        assert(cartridge.prg_rom == NULL);
        assert(cartridge.prg_ram == NULL);
        assert(cartridge.chr_memory == NULL);
        assert(image.data == NULL);

        printf("[OK] Memoria liberada\n");

        supported_count++;
    }

    closedir(directory);

    assert(supported_count > 0);

    printf("\n[OK] Cartuchos Mapper 0 testados: %d\n",
           supported_count);
}


static void test_chr_ram(void) {
    unsigned char rom_data[16 + 16384] = {0};

    rom_data[0] = 'N';
    rom_data[1] = 'E';
    rom_data[2] = 'S';
    rom_data[3] = 0x1A;

    rom_data[4] = 1;
    rom_data[5] = 0;

    RomImage image = {
        .data = rom_data,
        .size = sizeof(rom_data)
    };

    Cartridge cartridge = {0};
    char error[256] = {0};

    assert(cartridge_load(
        &image,
        &cartridge,
        error,
        sizeof(error)
    ) == 0);

    assert(cartridge.chr_is_ram);
    assert(cartridge.chr_memory != NULL);
    assert(cartridge.chr_memory_size == 8192);

    cartridge.chr_memory[0] = 0x55;
    cartridge.chr_memory[8191] = 0xAA;

    assert(cartridge.chr_memory[0] == 0x55);
    assert(cartridge.chr_memory[8191] == 0xAA);

    cartridge_free(&cartridge);

    printf("[OK] CHR RAM - 8 KB\n");
}

static void test_trainer(void) {
    unsigned char rom_data[
        16 + 512 + 16384 + 8192
    ] = {0};

    rom_data[0] = 'N';
    rom_data[1] = 'E';
    rom_data[2] = 'S';
    rom_data[3] = 0x1A;

    rom_data[4] = 1;
    rom_data[5] = 1;

    /* Indica presença de Trainer. */
    rom_data[6] = 0x04;

    /* Trainer começa depois do cabeçalho. */
    memset(
        rom_data + 16,
        0x5A,
        512
    );

    RomImage image = {
        .data = rom_data,
        .size = sizeof(rom_data)
    };

    Cartridge cartridge = {0};
    char error[256] = {0};

    assert(cartridge_load(
        &image,
        &cartridge,
        error,
        sizeof(error)
    ) == 0);

    assert(cartridge.prg_ram != NULL);
    assert(cartridge.prg_ram_size == 8192);

    /* Trainer deve estar em $7000-$71FF. */
    assert(cartridge.prg_ram[0x1000] == 0x5A);
    assert(cartridge.prg_ram[0x11FF] == 0x5A);

    cartridge_free(&cartridge);

    printf("[OK] Trainer - 512 bytes\n");
}


int main(void) {
    printf("=== NES Emulator - Cartridge Tests ===\n\n");

    test_all_supported_cartridges();

    printf("\n=== Testes de PRG RAM ===\n\n");

    /* iNES 1.0: header[8] igual a zero significa 8 KB */
    test_prg_ram_configuration(
        "PRG RAM iNES 1.0 - 8 KB",
        0, 0, TEST_PRG_RAM_SIZE, 0
    );

    /* NES 2.0: 64 << 7 = 8192 bytes de RAM volátil */
    test_prg_ram_configuration(
        "PRG RAM NES 2.0 - 8 KB volátil",
        1, 0x07, TEST_PRG_RAM_SIZE, 0
    );

    /* NES 2.0: 64 << 7 = 8192 bytes de NVRAM */
    test_prg_ram_configuration(
        "PRG NVRAM NES 2.0 - 8 KB",
        1, 0x70, TEST_PRG_RAM_SIZE, 1
    );
    printf("\n=== Testes adicionais ===\n\n");

    test_chr_ram();
    test_trainer();
    printf("\nTodos os testes de cartuchos passaram!\n");

    return 0;
}
