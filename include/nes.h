
#ifndef NES_H
#define NES_H

#include <stdbool.h>
#include <stddef.h>

#include "cpu.h"
#include "bus.h"
#include "ppu.h"
#include "cartridge.h"

typedef struct Nes {
    CPU cpu;
    Bus bus;
    PPU ppu;
    Cartridge cartridge;

    bool cartridge_loaded;
} Nes;

/* Inicializa os componentes do NES */
void nes_init(Nes *nes);

/* Carrega uma ROM e conecta o cartucho */
int nes_load_rom(Nes *nes, const char *path,
                 char *error, size_t error_size);

/* Executa um passo de sincronização da CPU e da PPU */
void nes_step(Nes *nes);

/* Libera os recursos */
void nes_free(Nes *nes);

#endif
