
#include "cartridge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define INES_HEADER_SIZE 16
#define PRG_UNIT_SIZE 16384
#define CHR_UNIT_SIZE 8192
#define TRAINER_SIZE 512

#define PRG_RAM_MAX_SIZE 8192
#define CHR_RAM_MAX_SIZE (128 * 1024)

static void set_error(
    char *error,
    size_t size,
    const char *message
) {
    if (error != NULL && size > 0) {
        snprintf(error, size, "%s", message);
    }
}

/* Calcula o tamanho de PRG-ROM ou CHR-ROM. */
static bool calculate_rom_size(
    uint8_t low,
    uint8_t high,
    uint64_t unit,
    bool nes2,
    uint64_t *result
) {
    if (result == NULL) {
        return false;
    }

    if (!nes2) {
        *result = (uint64_t)low * unit;
        return true;
    }

    /* Modo normal do NES 2.0. */
    if (high != 0x0F) {
        uint64_t count =
            ((uint64_t)high << 8) | low;

        if (count > UINT64_MAX / unit) {
            return false;
        }

        *result = count * unit;
        return true;
    }

    /* Modo exponencial do NES 2.0. */
    unsigned exponent = low >> 2;
    unsigned multiplier = low & 0x03;

    if (exponent >= 64) {
        return false;
    }

    uint64_t base = 1ULL << exponent;
    uint64_t factor = 2ULL * multiplier + 1ULL;

    if (base > UINT64_MAX / factor) {
        return false;
    }

    *result = base * factor;
    return true;
}

/* Calcula RAM NES 2.0 usando o campo shift. */
static uint64_t calculate_ram_size(uint8_t shift) {
    if (shift == 0) {
        return 0;
    }

    if (shift > 57) {
        return UINT64_MAX;
    }

    return 64ULL << shift;
}

/* Libera os recursos do cartucho. */
void cartridge_free(Cartridge *cartridge) {
    if (cartridge == NULL) {
        return;
    }

    free(cartridge->prg_rom);
    free(cartridge->prg_ram);
    free(cartridge->chr_memory);

    memset(cartridge, 0, sizeof(*cartridge));
}

int cartridge_load(
    const RomImage *image,
    Cartridge *cartridge,
    char *error,
    size_t error_size
) {
    if (image == NULL ||
        cartridge == NULL ||
        image->data == NULL) {

        set_error(
            error,
            error_size,
            "Argumentos invalidos."
        );

        return -1;
    }

    memset(cartridge, 0, sizeof(*cartridge));

    if (image->size < INES_HEADER_SIZE) {
        set_error(
            error,
            error_size,
            "Arquivo menor que o cabecalho NES."
        );

        return -1;
    }

    const uint8_t *header = image->data;

    /* Valida a assinatura NES. */
    if (header[0] != 'N' ||
        header[1] != 'E' ||
        header[2] != 'S' ||
        header[3] != 0x1A) {

        set_error(
            error,
            error_size,
            "Assinatura NES invalida."
        );

        return -1;
    }

    uint8_t flags6 = header[6];
    uint8_t flags7 = header[7];

    bool nes2 = (flags7 & 0x0C) == 0x08;
    bool has_trainer = (flags6 & 0x04) != 0;

    /* Identifica mapper e submapper. */
    uint16_t mapper =
        (uint16_t)((flags6 >> 4) | (flags7 & 0xF0));

    uint8_t submapper = 0;

    if (nes2) {
        mapper |=
            (uint16_t)(header[8] & 0x0F) << 8;

        submapper = header[8] >> 4;
    }

    /*
     * Mappers implementados:
     * Mapper 0 - NROM
     * Mapper 1 - MMC1 básico
     * Mapper 2 - UxROM básico
     */
    if (mapper != 0 &&
        mapper != 1 &&
        mapper != 2) {

        set_error(
            error,
            error_size,
            "Mapper nao suportado. Disponiveis: Mapper 0, Mapper 1 e Mapper 2."
        );

        return -1;
    }

    /* Tamanhos adicionais do NES 2.0. */
    uint8_t prg_msb =
        nes2 ? (header[9] & 0x0F) : 0;

    uint8_t chr_msb =
        nes2 ? (header[9] >> 4) : 0;

    uint64_t prg_size = 0;
    uint64_t chr_size = 0;

    if (!calculate_rom_size(
            header[4],
            prg_msb,
            PRG_UNIT_SIZE,
            nes2,
            &prg_size
        ) ||
        !calculate_rom_size(
            header[5],
            chr_msb,
            CHR_UNIT_SIZE,
            nes2,
            &chr_size
        )) {

        set_error(
            error,
            error_size,
            "Tamanho de ROM invalido ou excessivo."
        );

        return -1;
    }

    /* ========================================================
     * VALIDAÇÃO DO MAPPER 0 - NROM
     * ======================================================== */

    if (mapper == 0) {
        if (prg_size != 0x4000 &&
            prg_size != 0x8000) {

            set_error(
                error,
                error_size,
                "Mapper 0 exige PRG-ROM de 16 KB ou 32 KB."
            );

            return -1;
        }

        if (chr_size != 0 &&
            chr_size != 0x2000) {

            set_error(
                error,
                error_size,
                "Mapper 0 exige CHR-ROM de 8 KB ou CHR-RAM."
            );

            return -1;
        }
    }

    /* ========================================================
     * VALIDAÇÃO DO MAPPER 1 - MMC1
     * ======================================================== */

    if (mapper == 1) {
        if (prg_size < 0x8000 ||
            prg_size > 0x40000 ||
            (prg_size % 0x4000) != 0) {

            set_error(
                error,
                error_size,
                "Mapper 1 exige PRG-ROM de 32 KB a 256 KB, em bancos de 16 KB."
            );

            return -1;
        }

        if (chr_size != 0 &&
            (chr_size < 0x1000 ||
             chr_size > 0x20000 ||
             (chr_size % 0x1000) != 0)) {

            set_error(
                error,
                error_size,
                "Mapper 1 exige CHR-ROM em bancos de 4 KB, ate 128 KB, ou CHR-RAM."
            );

            return -1;
        }
    }

    /* ========================================================
     * VALIDAÇÃO DO MAPPER 2 - UXROM
     * ======================================================== */

    if (mapper == 2) {
        if (prg_size < 0x8000 ||
            (prg_size % 0x4000) != 0) {

            set_error(
                error,
                error_size,
                "Mapper 2 exige PRG-ROM com bancos de 16 KB e minimo de 32 KB."
            );

            return -1;
        }

        if (chr_size != 0 &&
            chr_size != 0x2000) {

            set_error(
                error,
                error_size,
                "Mapper 2 exige CHR-ROM de 8 KB ou CHR-RAM."
            );

            return -1;
        }
    }

    /* ========================================================
     * CALCULA PRG-RAM
     * ======================================================== */

    uint64_t prg_ram_size = 0;

    if (nes2) {
        uint8_t ram_shift = header[10] & 0x0F;
        uint8_t nvram_shift = header[10] >> 4;

        uint64_t volatile_ram =
            calculate_ram_size(ram_shift);

        uint64_t nonvolatile_ram =
            calculate_ram_size(nvram_shift);

        if (volatile_ram == UINT64_MAX ||
            nonvolatile_ram == UINT64_MAX ||
            volatile_ram > UINT64_MAX - nonvolatile_ram) {

            set_error(
                error,
                error_size,
                "Tamanho de PRG-RAM invalido."
            );

            return -1;
        }

        prg_ram_size =
            volatile_ram + nonvolatile_ram;

    } else {
        /*
         * iNES 1.0:
         * header[8] representa unidades de 8 KB.
         * Zero significa convencionalmente 8 KB.
         */
        prg_ram_size = header[8] == 0
            ? PRG_RAM_MAX_SIZE
            : (uint64_t)header[8] * PRG_RAM_MAX_SIZE;
    }

    if (prg_ram_size > PRG_RAM_MAX_SIZE) {
        set_error(
            error,
            error_size,
            "PRG-RAM maior que 8 KB ainda nao suportada."
        );

        return -1;
    }

    /* Trainer precisa de uma janela de RAM de 8 KB. */
    if (has_trainer &&
        prg_ram_size < PRG_RAM_MAX_SIZE) {

        prg_ram_size = PRG_RAM_MAX_SIZE;
    }

    /* ========================================================
     * CALCULA CHR-RAM / CHR-NVRAM
     * ======================================================== */

    uint64_t chr_ram_size = 0;

    if (chr_size == 0) {
        if (nes2) {
            uint8_t ram_shift = header[11] & 0x0F;
            uint8_t nvram_shift = header[11] >> 4;

            uint64_t volatile_ram =
                calculate_ram_size(ram_shift);

            uint64_t nonvolatile_ram =
                calculate_ram_size(nvram_shift);

            if (volatile_ram == UINT64_MAX ||
                nonvolatile_ram == UINT64_MAX ||
                volatile_ram > UINT64_MAX - nonvolatile_ram) {

                set_error(
                    error,
                    error_size,
                    "Tamanho de CHR-RAM invalido."
                );

                return -1;
            }

            chr_ram_size =
                volatile_ram + nonvolatile_ram;

            /*
             * Compatibilidade com imagens NES 2.0
             * que omitem a declaração de CHR-RAM.
             */
            if (chr_ram_size == 0) {
                chr_ram_size = 0x2000;
            }

        } else {
            /* iNES 1.0 utiliza convencionalmente 8 KB. */
            chr_ram_size = 0x2000;
        }

        if (chr_ram_size > CHR_RAM_MAX_SIZE) {
            set_error(
                error,
                error_size,
                "CHR-RAM maior que 128 KB ainda nao suportada."
            );

            return -1;
        }

        if (mapper == 0 || mapper == 2) {
            if (chr_ram_size != 0x2000) {
                set_error(
                    error,
                    error_size,
                    "Mapper 0 e Mapper 2 exigem CHR-RAM de 8 KB."
                );

                return -1;
            }
        }

        if (mapper == 1) {
            if (chr_ram_size < 0x1000 ||
                (chr_ram_size % 0x1000) != 0) {

                set_error(
                    error,
                    error_size,
                    "Mapper 1 exige CHR-RAM em bancos de 4 KB."
                );

                return -1;
            }
        }
    }

    /* ========================================================
     * VERIFICA LIMITES DO SISTEMA
     * ======================================================== */

    size_t offset = INES_HEADER_SIZE;
    const uint8_t *trainer = NULL;

    if (has_trainer) {
        if (offset > image->size ||
            image->size - offset < TRAINER_SIZE) {

            set_error(
                error,
                error_size,
                "Trainer incompleto."
            );

            return -1;
        }

        trainer = image->data + offset;
        offset += TRAINER_SIZE;
    }

    if (prg_size > SIZE_MAX ||
        chr_size > SIZE_MAX ||
        chr_ram_size > SIZE_MAX ||
        prg_ram_size > SIZE_MAX) {

        set_error(
            error,
            error_size,
            "ROM ou RAM grande demais para este sistema."
        );

        return -1;
    }

    size_t required_size = (size_t)prg_size;

    if ((size_t)chr_size > SIZE_MAX - required_size) {
        set_error(
            error,
            error_size,
            "Tamanho total invalido."
        );

        return -1;
    }

    required_size += (size_t)chr_size;

    if (offset > image->size ||
        required_size > image->size - offset) {

        set_error(
            error,
            error_size,
            "Dados PRG/CHR incompletos."
        );

        return -1;
    }

    /* ========================================================
     * ALOCA PRG-ROM
     * ======================================================== */

    cartridge->prg_rom = malloc((size_t)prg_size);

    if (cartridge->prg_rom == NULL) {
        set_error(
            error,
            error_size,
            "Falha ao alocar PRG-ROM."
        );

        return -1;
    }

    memcpy(
        cartridge->prg_rom,
        image->data + offset,
        (size_t)prg_size
    );

    cartridge->prg_rom_size = (size_t)prg_size;
    offset += (size_t)prg_size;

    /* ========================================================
     * ALOCA PRG-RAM
     * ======================================================== */

    if (prg_ram_size > 0) {
        cartridge->prg_ram_size =
            (size_t)prg_ram_size;

        cartridge->prg_ram = calloc(
            1,
            cartridge->prg_ram_size
        );

        if (cartridge->prg_ram == NULL) {
            cartridge_free(cartridge);

            set_error(
                error,
                error_size,
                "Falha ao alocar PRG-RAM."
            );

            return -1;
        }
    }

    /* Copia Trainer para $7000-$71FF. */
    if (trainer != NULL) {
        if (cartridge->prg_ram == NULL ||
            cartridge->prg_ram_size < 0x1200) {

            cartridge_free(cartridge);

            set_error(
                error,
                error_size,
                "PRG-RAM insuficiente para armazenar o Trainer."
            );

            return -1;
        }

        memcpy(
            cartridge->prg_ram + 0x1000,
            trainer,
            TRAINER_SIZE
        );
    }

    /* ========================================================
     * ALOCA CHR-ROM OU CHR-RAM
     * ======================================================== */

    if (chr_size == 0) {
        cartridge->chr_memory_size =
            (size_t)chr_ram_size;

        cartridge->chr_is_ram = true;

        cartridge->chr_memory = calloc(
            1,
            cartridge->chr_memory_size
        );

    } else {
        cartridge->chr_memory_size =
            (size_t)chr_size;

        cartridge->chr_is_ram = false;

        cartridge->chr_memory = malloc(
            cartridge->chr_memory_size
        );

        if (cartridge->chr_memory != NULL) {
            memcpy(
                cartridge->chr_memory,
                image->data + offset,
                cartridge->chr_memory_size
            );
        }
    }

    if (cartridge->chr_memory == NULL) {
        cartridge_free(cartridge);

        set_error(
            error,
            error_size,
            "Falha ao alocar memoria CHR."
        );

        return -1;
    }

    /* ========================================================
     * INFORMAÇÕES DO CARTUCHO
     * ======================================================== */

    cartridge->mapper = mapper;
    cartridge->submapper = submapper;

    cartridge->mapper_bank_select = 0;

    cartridge->nes2_format = nes2;

    /* Registradores do MMC1. */
    cartridge->mmc1_shift_register = 0x10;
    cartridge->mmc1_control = 0x0C;
    cartridge->mmc1_chr_bank0 = 0;
    cartridge->mmc1_chr_bank1 = 0;
    cartridge->mmc1_prg_bank = 0;

    cartridge->battery_backed =
        (flags6 & 0x02) != 0 ||
        (nes2 && (
            (header[10] >> 4) != 0 ||
            (header[11] >> 4) != 0
        ));

    /* ========================================================
     * ESPELHAMENTO INICIAL
     * ======================================================== */

    if (flags6 & 0x08) {
        cartridge->mirroring = MIRROR_FOUR_SCREEN;

    } else if (flags6 & 0x01) {
        cartridge->mirroring = MIRROR_VERTICAL;

    } else {
        cartridge->mirroring = MIRROR_HORIZONTAL;
    }

    return 0;
}
