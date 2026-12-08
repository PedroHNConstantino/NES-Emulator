#ifndef NES_MAPPER_H
#define NES_MAPPER_H

#include <stdbool.h>
#include <stdint.h>

#include "cartridge.h"

bool mapper_cpu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
);

bool mapper_cpu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
);

bool mapper_ppu_read(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t *value
);

bool mapper_ppu_write(
    Cartridge *cartridge,
    uint16_t address,
    uint8_t value
);

Mirroring mapper_get_mirroring(Cartridge *cartridge);

#endif