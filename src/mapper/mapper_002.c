#include "mapper.h"

#include <stddef.h>

bool mapper_002_cpu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
) {
    if (cartridge == NULL || value == NULL) {
        return false;
    }

    if (address >= 0x6000 && address <= 0x7FFF) {
        if (cartridge->prg_ram == NULL ||
            cartridge->prg_ram_size == 0) {
            return false;
        }

        size_t offset =
            (size_t)(address - 0x6000) %
            cartridge->prg_ram_size;

        *value = cartridge->prg_ram[offset];
        return true;
    }

    if (address < 0x8000 ||
        cartridge->prg_rom == NULL ||
        cartridge->prg_rom_size < 0x8000) {
        return false;
    }

    size_t bank_count =
        cartridge->prg_rom_size / 0x4000;

    size_t bank;

    if (address < 0xC000) {
        bank = cartridge->mapper_bank_select % bank_count;
    } else {
        bank = bank_count - 1;
    }

    size_t offset =
        bank * 0x4000 +
        (size_t)(address & 0x3FFF);

    if (offset >= cartridge->prg_rom_size) {
        return false;
    }

    *value = cartridge->prg_rom[offset];
    return true;
}

bool mapper_002_cpu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
) {
    if (cartridge == NULL) {
        return false;
    }

    if (address >= 0x6000 && address <= 0x7FFF) {
        if (cartridge->prg_ram == NULL ||
            cartridge->prg_ram_size == 0) {
            return false;
        }

        size_t offset =
            (size_t)(address - 0x6000) %
            cartridge->prg_ram_size;

        cartridge->prg_ram[offset] = value;
        return true;
    }

    if (address >= 0x8000) {
        size_t bank_count =
            cartridge->prg_rom_size / 0x4000;

        if (bank_count == 0) {
            return false;
        }

        cartridge->mapper_bank_select =
            (uint32_t)value % (uint32_t)bank_count;

        return true;
    }

    return false;
}

bool mapper_002_ppu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
) {
    if (cartridge == NULL || value == NULL ||
        address > 0x1FFF ||
        cartridge->chr_memory == NULL ||
        cartridge->chr_memory_size == 0) {
        return false;
    }

    size_t offset =
        (size_t)address % cartridge->chr_memory_size;

    *value = cartridge->chr_memory[offset];
    return true;
}

bool mapper_002_ppu_write(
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
        (size_t)address % cartridge->chr_memory_size;

    cartridge->chr_memory[offset] = value;
    return true;
}