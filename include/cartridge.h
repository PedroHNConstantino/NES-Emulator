
#ifndef NES_CARTRIDGE_H
#define NES_CARTRIDGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rom_loader.h"

#define CARTRIDGE_NROM_CHR_RAM_SIZE 8192

typedef enum {
    MIRROR_HORIZONTAL,
    MIRROR_VERTICAL,
    MIRROR_FOUR_SCREEN,
    MIRROR_SINGLE_SCREEN_LOWER,
    MIRROR_SINGLE_SCREEN_UPPER
} Mirroring;

typedef struct Cartridge {
    uint8_t *prg_rom;
    size_t prg_rom_size;

    uint8_t *prg_ram;
    size_t prg_ram_size;

    uint8_t *chr_memory;
    size_t chr_memory_size;
    bool chr_is_ram;

    uint16_t mapper;
    uint8_t submapper;

    /* Estado dos mappers com bancos selecionáveis. */
    uint32_t mapper_bank_select;

    /* Registradores do MMC1 (Mapper 1). */
    uint8_t mmc1_shift_register;
    uint8_t mmc1_control;
    uint8_t mmc1_chr_bank0;
    uint8_t mmc1_chr_bank1;
    uint8_t mmc1_prg_bank;

    Mirroring mirroring;

    bool battery_backed;
    bool nes2_format;
} Cartridge;

int cartridge_load(
    const RomImage *image,
    Cartridge *cartridge,
    char *error,
    size_t error_size
);

void cartridge_free(Cartridge *cartridge);

#endif
