
#include "bus.h"

#include "ppu.h"
#include "cartridge.h"
#include "controller.h"
#include "apu.h"
#include "mapper.h"

#include <string.h>

/* ============================================================
   INICIALIZAÇÃO DO BUS
   ============================================================ */

void bus_init(Bus *bus) {

    if (bus == NULL) {
        return;
    }

    memset(bus, 0, sizeof(Bus));

    controller_init(&bus->controllers[0]);
    controller_init(&bus->controllers[1]);

    apu_init(&bus->apu);
}

/* ============================================================
   CONEXÕES
   ============================================================ */

void bus_connect_ppu(Bus *bus, PPU *ppu) {

    if (bus == NULL) {
        return;
    }

    bus->ppu = ppu;
}

void bus_connect_cartridge(Bus *bus, Cartridge *cartridge) {

    if (bus == NULL) {
        return;
    }

    bus->cartridge = cartridge;
}

/* ============================================================
   DECODIFICAÇÃO DE ENDEREÇOS
   ============================================================ */

BusRegion bus_decode_address(uint16_t address) {

    if (address <= 0x1FFF) {
        return BUS_REGION_RAM;
    }

    if (address <= 0x3FFF) {
        return BUS_REGION_PPU;
    }

    if (address <= 0x4017) {
        return BUS_REGION_APU_IO;
    }

    if (address <= 0x401F) {
        return BUS_REGION_APU_TEST;
    }

    if (address <= 0x5FFF) {
        return BUS_REGION_EXPANSION;
    }

    if (address <= 0x7FFF) {
        return BUS_REGION_CARTRIDGE_RAM;
    }

    return BUS_REGION_CARTRIDGE_PRG;
}

/* ============================================================
   LEITURA DO BUS
   ============================================================ */

uint8_t bus_read(Bus *bus, uint16_t address) {

    if (bus == NULL) {
        return 0;
    }

    uint8_t value = bus->open_bus;

    switch (bus_decode_address(address)) {

        /* RAM */

        case BUS_REGION_RAM:

            value = bus->ram[address & 0x07FF];

            break;

        /* PPU */

        case BUS_REGION_PPU:

            if (bus->ppu != NULL) {

                value = ppu_cpu_read(
                    bus->ppu,
                    0x2000 | (address & 0x0007)
                );
            }

            break;

        /* APU E CONTROLES */

        case BUS_REGION_APU_IO:

            switch (address) {

                /* Status da APU */

                case 0x4015:

                    value = (bus->open_bus & 0x20) |
                            (apu_read(&bus->apu, address) & 0xDF);

                    break;

                /* Controle 1 */

                case 0x4016:

                    value = (bus->open_bus & 0xE0) |
                            controller_read(&bus->controllers[0]);

                    break;

                /* Controle 2 */

                case 0x4017:

                    value = (bus->open_bus & 0xE0) |
                            controller_read(&bus->controllers[1]);

                    break;

                default:

                    /*
                     * Os demais registradores da APU
                     * são somente para escrita.
                     */

                    break;
            }

            break;

        /* REGIÃO DE TESTES DA APU */

        case BUS_REGION_APU_TEST:

            /*
             * Registradores de teste não implementados.
             */

            break;

        /* EXPANSÃO */

        case BUS_REGION_EXPANSION:

            break;

        /* RAM DO CARTUCHO */

        case BUS_REGION_CARTRIDGE_RAM:

            if (bus->cartridge != NULL) {
                mapper_cpu_read(
                    bus->cartridge,
                    address,
                    &value
                );
            }

            break;

        /* ROM DO CARTUCHO */

        case BUS_REGION_CARTRIDGE_PRG:

            if (bus->cartridge != NULL) {
                mapper_cpu_read(
                    bus->cartridge,
                    address,
                    &value
                );
            }

            break;
    }

    bus->open_bus = value;

    return value;
}

/* ============================================================
   ESCRITA NO BUS
   ============================================================ */

void bus_write(Bus *bus, uint16_t address, uint8_t value) {

    if (bus == NULL) {
        return;
    }

    bus->open_bus = value;

    switch (bus_decode_address(address)) {

        /* RAM */

        case BUS_REGION_RAM:

            bus->ram[address & 0x07FF] = value;

            break;

        /* PPU */

        case BUS_REGION_PPU:

            if (bus->ppu != NULL) {

                ppu_cpu_write(
                    bus->ppu,
                    0x2000 | (address & 0x0007),
                    value
                );
            }

            break;

        /* APU E CONTROLES */

        case BUS_REGION_APU_IO:

            switch (address) {

                /* Registradores da APU */

                case 0x4000:
                case 0x4001:
                case 0x4002:
                case 0x4003:

                case 0x4004:
                case 0x4005:
                case 0x4006:
                case 0x4007:

                case 0x4008:
                case 0x4009:
                case 0x400A:
                case 0x400B:

                case 0x400C:
                case 0x400D:
                case 0x400E:
                case 0x400F:

                case 0x4010:
                case 0x4011:
                case 0x4012:
                case 0x4013:

                case 0x4015:
                case 0x4017:

                    apu_write(&bus->apu, address, value);

                    break;

                /* DMA da OAM */

                case 0x4014:

                    if (bus->ppu != NULL) {

                        uint16_t source =
                            (uint16_t)value << 8;

                        uint8_t start =
                            bus->ppu->oam_address;

                        for (unsigned int i = 0; i < 256; i++) {

                            uint8_t data = bus_read(
                                bus,
                                (uint16_t)(source + i)
                            );

                            bus->ppu->oam[
                                (uint8_t)(start + i)
                            ] = data;
                        }

                        bus->dma_cycles = 513;
                    }

                    break;

                /* Strobe dos controles */

                case 0x4016:

                    controller_write(
                        &bus->controllers[0],
                        value
                    );

                    controller_write(
                        &bus->controllers[1],
                        value
                    );

                    break;

                default:

                    break;
            }

            break;

        /* REGIÃO DE TESTES DA APU */

        case BUS_REGION_APU_TEST:

            break;

        /* EXPANSÃO */

        case BUS_REGION_EXPANSION:

            break;

        /* RAM DO CARTUCHO */

        case BUS_REGION_CARTRIDGE_RAM:

            if (bus->cartridge != NULL &&
                bus->cartridge->mapper == 0 &&
                bus->cartridge->prg_ram != NULL &&
                bus->cartridge->prg_ram_size == 0x2000) {

                uint32_t offset = address - 0x6000;

                bus->cartridge->prg_ram[offset] = value;
            }

            break;

        /* ROM DO CARTUCHO */

        case BUS_REGION_CARTRIDGE_PRG:

            /*
             * A ROM não permite escrita no Mapper 0.
             */

            break;
    }
}
