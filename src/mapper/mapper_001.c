
#include "mapper.h"

#include <stddef.h>
#include <stdint.h>

#define MMC1_PRG_BANK_SIZE 0x4000u
#define MMC1_CHR_BANK_SIZE 0x1000u
#define MMC1_PRG_RAM_START 0x6000u
#define MMC1_PRG_ROM_START 0x8000u

static size_t mmc1_prg_bank_count(const Cartridge *cartridge) {
    if (cartridge == NULL) {
        return 0;
    }

    return cartridge->prg_rom_size / MMC1_PRG_BANK_SIZE;
}

static size_t mmc1_chr_bank_count(const Cartridge *cartridge) {
    if (cartridge == NULL) {
        return 0;
    }

    return cartridge->chr_memory_size / MMC1_CHR_BANK_SIZE;
}

/* ============================================================
 * MAPEAMENTO PRG-ROM
 * ============================================================ */

static size_t mmc1_get_prg_offset(
    const Cartridge *cartridge,
    uint16_t address
) {
    size_t bank_count = mmc1_prg_bank_count(cartridge);

    if (bank_count == 0 || address < MMC1_PRG_ROM_START) {
        return SIZE_MAX;
    }

    size_t bank = 0;
    size_t offset = address & 0x3FFF;

    uint8_t mode =
        (cartridge->mmc1_control >> 2) & 0x03;

    size_t selected =
        cartridge->mmc1_prg_bank & 0x0F;

    switch (mode) {
        case 0:
        case 1: {
            /*
             * Modo 32 KB.
             * Seleciona um par alinhado de bancos de 16 KB.
             */
            size_t pair_count = bank_count / 2;

            if (pair_count == 0) {
                return SIZE_MAX;
            }

            size_t pair =
                ((selected & 0x0E) / 2) % pair_count;

            bank = pair * 2;

            if (address >= 0xC000) {
                bank++;
            }

            break;
        }

        case 2:
            /* Primeiro banco fixo; segundo selecionável. */
            if (address < 0xC000) {
                bank = 0;
            } else {
                bank = selected % bank_count;
            }
            break;

        case 3:
        default:
            /* Primeiro banco selecionável; último fixo. */
            if (address < 0xC000) {
                bank = selected % bank_count;
            } else {
                bank = bank_count - 1;
            }
            break;
    }

    size_t result =
        bank * MMC1_PRG_BANK_SIZE + offset;

    if (result >= cartridge->prg_rom_size) {
        return SIZE_MAX;
    }

    return result;
}

/* ============================================================
 * MAPEAMENTO CHR-ROM / CHR-RAM
 * ============================================================ */

static size_t mmc1_get_chr_offset(
    const Cartridge *cartridge,
    uint16_t address
) {
    size_t bank_count = mmc1_chr_bank_count(cartridge);

    if (bank_count == 0 || address > 0x1FFF) {
        return SIZE_MAX;
    }

    size_t bank = 0;
    size_t offset = address & 0x0FFF;

    if ((cartridge->mmc1_control & 0x10) == 0) {
        /*
         * Modo 8 KB.
         * O registrador CHR0 seleciona um par alinhado.
         */
        size_t pair_count = bank_count / 2;

        if (pair_count == 0) {
            bank = 0;
        } else {
            size_t pair =
                ((cartridge->mmc1_chr_bank0 & 0x1E) / 2)
                % pair_count;

            bank = pair * 2;

            if (address >= 0x1000) {
                bank++;
            }
        }
    } else {
        /*
         * Modo 4 KB.
         * CHR0 e CHR1 selecionam bancos independentes.
         */
        if (address < 0x1000) {
            bank =
                cartridge->mmc1_chr_bank0 % bank_count;
        } else {
            bank =
                cartridge->mmc1_chr_bank1 % bank_count;
        }
    }

    size_t result =
        bank * MMC1_CHR_BANK_SIZE + offset;

    if (result >= cartridge->chr_memory_size) {
        return SIZE_MAX;
    }

    return result;
}

/* ============================================================
 * PRG-RAM
 * ============================================================ */

static bool mmc1_prg_ram_enabled(
    const Cartridge *cartridge
) {
    if (cartridge == NULL) {
        return false;
    }

    return (cartridge->mmc1_prg_bank & 0x10) == 0;
}

static size_t mmc1_get_prg_ram_offset(
    const Cartridge *cartridge,
    uint16_t address
) {
    if (cartridge == NULL ||
        cartridge->prg_ram == NULL ||
        cartridge->prg_ram_size == 0 ||
        address < MMC1_PRG_RAM_START ||
        address >= MMC1_PRG_ROM_START) {

        return SIZE_MAX;
    }

    /*
     * A janela de endereçamento da PRG-RAM possui 8 KB.
     * Memórias menores são espelhadas dentro dessa janela.
     */
    return (size_t)(address - MMC1_PRG_RAM_START)
        % cartridge->prg_ram_size;
}

/* ============================================================
 * CPU READ
 * ============================================================ */

bool mapper_001_cpu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
) {
    if (cartridge == NULL || value == NULL) {
        return false;
    }

    if (address >= MMC1_PRG_RAM_START &&
        address < MMC1_PRG_ROM_START) {

        if (!mmc1_prg_ram_enabled(cartridge)) {
            return false;
        }

        size_t offset =
            mmc1_get_prg_ram_offset(cartridge, address);

        if (offset == SIZE_MAX) {
            return false;
        }

        *value = cartridge->prg_ram[offset];
        return true;
    }

    if (address >= MMC1_PRG_ROM_START) {
        if (cartridge->prg_rom == NULL ||
            cartridge->prg_rom_size == 0) {
            return false;
        }

        size_t offset =
            mmc1_get_prg_offset(cartridge, address);

        if (offset == SIZE_MAX) {
            return false;
        }

        *value = cartridge->prg_rom[offset];
        return true;
    }

    return false;
}

/* ============================================================
 * CPU WRITE
 * ============================================================ */

bool mapper_001_cpu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
) {
    if (cartridge == NULL) {
        return false;
    }

    if (address >= MMC1_PRG_RAM_START &&
        address < MMC1_PRG_ROM_START) {

        if (!mmc1_prg_ram_enabled(cartridge)) {
            return false;
        }

        size_t offset =
            mmc1_get_prg_ram_offset(cartridge, address);

        if (offset == SIZE_MAX) {
            return false;
        }

        cartridge->prg_ram[offset] = value;
        return true;
    }

    if (address < MMC1_PRG_ROM_START) {
        return false;
    }

    /* Bit 7 reinicia o registrador serial. */
    if (value & 0x80) {
        cartridge->mmc1_shift_register = 0x10;
        cartridge->mmc1_control |= 0x0C;
        return true;
    }

    /*
     * Recebe um bit por escrita.
     * O primeiro bit recebido termina na posição 0
     * do valor serial após as cinco escritas.
     */
    bool complete =
        (cartridge->mmc1_shift_register & 1) != 0;

    cartridge->mmc1_shift_register >>= 1;

    cartridge->mmc1_shift_register |=
        (uint8_t)((value & 1) << 4);

    if (complete) {
        uint8_t data =
            cartridge->mmc1_shift_register & 0x1F;

        if (address < 0xA000) {
            cartridge->mmc1_control = data;

        } else if (address < 0xC000) {
            cartridge->mmc1_chr_bank0 = data;

        } else if (address < 0xE000) {
            cartridge->mmc1_chr_bank1 = data;

        } else {
            cartridge->mmc1_prg_bank = data;
        }

        cartridge->mmc1_shift_register = 0x10;
    }

    return true;
}

/* ============================================================
 * PPU READ
 * ============================================================ */

bool mapper_001_ppu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
) {
    if (cartridge == NULL ||
        value == NULL ||
        address > 0x1FFF ||
        cartridge->chr_memory == NULL ||
        cartridge->chr_memory_size == 0) {

        return false;
    }

    size_t offset =
        mmc1_get_chr_offset(cartridge, address);

    if (offset == SIZE_MAX) {
        return false;
    }

    *value = cartridge->chr_memory[offset];
    return true;
}

/* ============================================================
 * PPU WRITE
 * ============================================================ */

bool mapper_001_ppu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
) {
    if (cartridge == NULL ||
        address > 0x1FFF ||
        !cartridge->chr_is_ram ||
        cartridge->chr_memory == NULL ||
        cartridge->chr_memory_size == 0) {

        return false;
    }

    size_t offset =
        mmc1_get_chr_offset(cartridge, address);

    if (offset == SIZE_MAX) {
        return false;
    }

    cartridge->chr_memory[offset] = value;
    return true;
}

/* ============================================================
 * MIRRORING
 * ============================================================ */

Mirroring mapper_001_get_mirroring(
    Cartridge *cartridge
) {
    if (cartridge == NULL) {
        return MIRROR_VERTICAL;
    }

    /* Quatro telas é uma configuração física fixa. */
    if (cartridge->mirroring == MIRROR_FOUR_SCREEN) {
        return MIRROR_FOUR_SCREEN;
    }

    switch (cartridge->mmc1_control & 0x03) {
        case 0:
            return MIRROR_SINGLE_SCREEN_LOWER;

        case 1:
            return MIRROR_SINGLE_SCREEN_UPPER;

        case 2:
            return MIRROR_VERTICAL;

        case 3:
        default:
            return MIRROR_HORIZONTAL;
    }
}
