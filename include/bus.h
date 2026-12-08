
#ifndef NES_BUS_H
#define NES_BUS_H

#include <stdint.h>

#include "controller.h"
#include "apu.h"

#define BUS_RAM_SIZE 2048

typedef struct PPU PPU;
typedef struct Cartridge Cartridge;

typedef enum {
    BUS_REGION_RAM,
    BUS_REGION_PPU,
    BUS_REGION_APU_IO,
    BUS_REGION_APU_TEST,
    BUS_REGION_EXPANSION,
    BUS_REGION_CARTRIDGE_RAM,
    BUS_REGION_CARTRIDGE_PRG
} BusRegion;

typedef struct Bus {
    uint8_t ram[BUS_RAM_SIZE];

    uint8_t open_bus;
    uint16_t dma_cycles;

    PPU *ppu;
    Cartridge *cartridge;

    Controller controllers[2];

    APU apu;

} Bus;

void bus_init(Bus *bus);

void bus_connect_ppu(Bus *bus, PPU *ppu);
void bus_connect_cartridge(Bus *bus, Cartridge *cartridge);

BusRegion bus_decode_address(uint16_t address);

uint8_t bus_read(Bus *bus, uint16_t address);
void bus_write(Bus *bus, uint16_t address, uint8_t value);

#endif
