
#include "mapper.h"

#include <stddef.h>
#include <stdint.h>

#define MAPPER_000_PRG_RAM_SIZE 0x2000
#define MAPPER_000_PRG_BANK_SIZE 0x4000

bool mapper_000_cpu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
) {
    if (cartridge == NULL || value == NULL) {
        return false;
    }

    /* PRG RAM: somente 8 KB são suportados */
    if (address >= 0x6000 && address <= 0x7FFF) {
        if (cartridge->prg_ram == NULL ||
            cartridge->prg_ram_size != MAPPER_000_PRG_RAM_SIZE) {
            return false;
        }

        size_t offset = (size_t)(address - 0x6000);
        *value = cartridge->prg_ram[offset];

        return true;
    }

    /* PRG ROM */
    if (address >= 0x8000) {
        if (cartridge->prg_rom == NULL ||
            cartridge->prg_rom_size == 0) {
            return false;
        }

        size_t offset = (size_t)(address - 0x8000);

        /* NROM-128: espelha os 16 KB nos 32 KB */
        if (cartridge->prg_rom_size == MAPPER_000_PRG_BANK_SIZE) {
            offset %= MAPPER_000_PRG_BANK_SIZE;
        } else {
            offset %= cartridge->prg_rom_size;
        }

        *value = cartridge->prg_rom[offset];

        return true;
    }

    return false;
}

bool mapper_000_cpu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
) {
    if (cartridge == NULL) {
        return false;
    }

    /* PRG RAM: somente 8 KB são suportados */
    if (address >= 0x6000 && address <= 0x7FFF) {
        if (cartridge->prg_ram == NULL ||
            cartridge->prg_ram_size != MAPPER_000_PRG_RAM_SIZE) {
            return false;
        }

        size_t offset = (size_t)(address - 0x6000);
        cartridge->prg_ram[offset] = value;

        return true;
    }

    /* NROM não permite escrita na PRG ROM */
    if (address >= 0x8000) {
        return true;
    }

    return false;
}

bool mapper_000_ppu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
) {
    if (cartridge == NULL || value == NULL ||
        address > 0x1FFF) {
        return false;
    }

    if (cartridge->chr_memory == NULL ||
        cartridge->chr_memory_size == 0) {
        return false;
    }

    size_t offset = (size_t)address;

    if (offset >= cartridge->chr_memory_size) {
        return false;
    }

    *value = cartridge->chr_memory[offset];

    return true;
}

bool mapper_000_ppu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
) {
    if (cartridge == NULL || address > 0x1FFF) {
        return false;
    }

    /* CHR-ROM não permite escrita */
    if (!cartridge->chr_is_ram ||
        cartridge->chr_memory == NULL ||
        cartridge->chr_memory_size == 0) {
        return false;
    }

    size_t offset = (size_t)address;

    if (offset >= cartridge->chr_memory_size) {
        return false;
    }

    cartridge->chr_memory[offset] = value;

    return true;
}
