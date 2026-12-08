
#include "mapper.h"

/* Mapper 0 - NROM */
bool mapper_000_cpu_read(Cartridge *, uint16_t, uint8_t *);
bool mapper_000_cpu_write(Cartridge *, uint16_t, uint8_t);
bool mapper_000_ppu_read(Cartridge *, uint16_t, uint8_t *);
bool mapper_000_ppu_write(Cartridge *, uint16_t, uint8_t);

/* Mapper 1 - MMC1 */
bool mapper_001_cpu_read(Cartridge *, uint16_t, uint8_t *);
bool mapper_001_cpu_write(Cartridge *, uint16_t, uint8_t);
bool mapper_001_ppu_read(Cartridge *, uint16_t, uint8_t *);
bool mapper_001_ppu_write(Cartridge *, uint16_t, uint8_t);
Mirroring mapper_001_get_mirroring(Cartridge *);

/* Mapper 2 - UxROM */
bool mapper_002_cpu_read(Cartridge *, uint16_t, uint8_t *);
bool mapper_002_cpu_write(Cartridge *, uint16_t, uint8_t);
bool mapper_002_ppu_read(Cartridge *, uint16_t, uint8_t *);
bool mapper_002_ppu_write(Cartridge *, uint16_t, uint8_t);

bool mapper_cpu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
) {
    if (cartridge == NULL) return false;

    switch (cartridge->mapper) {
        case 0:
            return mapper_000_cpu_read(cartridge, address, value);

        case 1:
            return mapper_001_cpu_read(cartridge, address, value);

        case 2:
            return mapper_002_cpu_read(cartridge, address, value);

        default:
            return false;
    }
}

bool mapper_cpu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
) {
    if (cartridge == NULL) return false;

    switch (cartridge->mapper) {
        case 0:
            return mapper_000_cpu_write(cartridge, address, value);

        case 1:
            return mapper_001_cpu_write(cartridge, address, value);

        case 2:
            return mapper_002_cpu_write(cartridge, address, value);

        default:
            return false;
    }
}

bool mapper_ppu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
) {
    if (cartridge == NULL) return false;

    switch (cartridge->mapper) {
        case 0:
            return mapper_000_ppu_read(cartridge, address, value);

        case 1:
            return mapper_001_ppu_read(cartridge, address, value);

        case 2:
            return mapper_002_ppu_read(cartridge, address, value);

        default:
            return false;
    }
}

bool mapper_ppu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
) {
    if (cartridge == NULL) return false;

    switch (cartridge->mapper) {
        case 0:
            return mapper_000_ppu_write(cartridge, address, value);

        case 1:
            return mapper_001_ppu_write(cartridge, address, value);

        case 2:
            return mapper_002_ppu_write(cartridge, address, value);

        default:
            return false;
    }
}

Mirroring mapper_get_mirroring(Cartridge *cartridge) {
    if (cartridge == NULL) {
        return MIRROR_VERTICAL;
    }

    if (cartridge->mapper == 1) {
        return mapper_001_get_mirroring(cartridge);
    }

    return cartridge->mirroring;
}
