
#include "nes.h"
#include "rom_loader.h"
#include "apu.h"

#include <stdint.h>
#include <string.h>

/* ============================================================
   INICIALIZAÇÃO
   ============================================================ */

void nes_init(Nes *nes) {

    if (nes == NULL) {
        return;
    }

    memset(nes, 0, sizeof(Nes));

    cpu_init(&nes->cpu);
    bus_init(&nes->bus);
    ppu_init(&nes->ppu);

    nes->cpu.bus = &nes->bus;

    nes->bus.ppu = &nes->ppu;
}

/* ============================================================
   CARREGAMENTO DA ROM
   ============================================================ */

int nes_load_rom(
    Nes *nes,
    const char *path,
    char *error,
    size_t error_size
) {

    if (nes == NULL || path == NULL) {
        return -1;
    }

    RomImage image = {0};

    if (
        rom_loader_load(
            path,
            &image,
            error,
            error_size
        ) != 0
    ) {
        return -1;
    }

    if (nes->cartridge_loaded) {

        cartridge_free(&nes->cartridge);

        nes->cartridge_loaded = false;
    }

    if (
        cartridge_load(
            &image,
            &nes->cartridge,
            error,
            error_size
        ) != 0
    ) {

        rom_loader_free(&image);

        return -1;
    }

    rom_loader_free(&image);

    nes->cartridge_loaded = true;

    nes->bus.cartridge = &nes->cartridge;

    ppu_connect_cartridge(
        &nes->ppu,
        &nes->cartridge
    );

    cpu_reset(&nes->cpu);

    return 0;
}

/* ============================================================
   EXECUÇÃO E SINCRONIZAÇÃO
   ============================================================ */

void nes_step(Nes *nes) {

    if (nes == NULL || !nes->cartridge_loaded) {
        return;
    }

    if (nes->cpu.jammed) {
        return;
    }

    uint64_t cycles_before = nes->cpu.cycles;

    nes->cpu.clocked_cycles = 0;
    nes->cpu.stepping = true;

    /*
     * Executa uma instrução da CPU.
     *
     * Cada acesso à memória avança automaticamente
     * a PPU e o APU por meio de cpu_clock_cycles().
     */

    cpu_step(&nes->cpu);

    nes->cpu.stepping = false;

    /*
     * Processa DMA.
     */

    if (nes->bus.dma_cycles > 0) {

        uint16_t dma_cycles =
            nes->bus.dma_cycles +
            (uint16_t)(nes->cpu.cycles & 1);

        nes->cpu.cycles += dma_cycles;

        nes->bus.dma_cycles = 0;
    }

    /*
     * Calcula os ciclos totais consumidos.
     */

    uint64_t elapsed_cycles =
        nes->cpu.cycles - cycles_before;

    uint64_t synchronized_cycles =
        nes->cpu.clocked_cycles;

    if (synchronized_cycles > elapsed_cycles) {
        synchronized_cycles = elapsed_cycles;
    }

    uint64_t remaining_cycles =
        elapsed_cycles - synchronized_cycles;

    /*
     * Sincroniza os ciclos restantes.
     *
     * Isso inclui ciclos internos da CPU e ciclos
     * consumidos pelo DMA.
     */

    if (remaining_cycles > 0) {

        /*
         * APU: um clock por ciclo restante.
         */
        for (uint64_t i = 0; i < remaining_cycles; i++) {

            apu_clock(&nes->bus.apu);
        }

        /*
         * PPU: três clocks por ciclo restante.
         */
        ppu_step(
            &nes->ppu,
            (uint32_t)(remaining_cycles * 3)
        );
    }

    /*
     * Encaminha NMI da PPU para a CPU.
     */

    if (nes->ppu.nmi_pending) {

        cpu_request_nmi(&nes->cpu);

        nes->ppu.nmi_pending = false;
    }
}

/* ============================================================
   LIBERAÇÃO
   ============================================================ */

void nes_free(Nes *nes) {

    if (nes == NULL) {
        return;
    }

    if (nes->cartridge_loaded) {

        cartridge_free(&nes->cartridge);

        nes->cartridge_loaded = false;
    }

    nes->bus.cartridge = NULL;
    nes->ppu.cartridge = NULL;
}
