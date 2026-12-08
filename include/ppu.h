
#ifndef NES_PPU_H
#define NES_PPU_H

#include <stdbool.h>
#include <stdint.h>

#define PPU_OAM_SIZE 256
#define PPU_PALETTE_SIZE 32
#define PPU_VRAM_SIZE 4096

typedef struct Cartridge Cartridge;

typedef struct PPU {
    /* Registradores */
    uint8_t control;
    uint8_t mask;
    uint8_t status;
    uint8_t oam_address;
    uint8_t oam_data;

    /* Memória dos sprites */
    uint8_t oam[PPU_OAM_SIZE];

    /* Memória interna */
    uint8_t vram[PPU_VRAM_SIZE];
    uint8_t palette[PPU_PALETTE_SIZE];
    /* Framebuffer: 256 x 240 pixels em ARGB8888 */
    uint32_t framebuffer[256 * 240];
    bool background_opaque[256 * 240];

    /* Registradores internos de endereço */
    uint16_t v;
    uint16_t t;
    uint8_t fine_x;
    bool write_latch;

    uint16_t scanline_v[240];
    uint8_t scanline_fine_x[240];

    /* Pipeline de renderização do cenário */
    uint16_t bg_pattern_shift_low;
    uint16_t bg_pattern_shift_high;

    uint16_t bg_attribute_shift_low;
    uint16_t bg_attribute_shift_high;

    uint8_t bg_next_tile_id;
    uint8_t bg_next_tile_attribute;
    uint8_t bg_next_tile_low;
    uint8_t bg_next_tile_high;


    /* Buffer de leitura */
    uint8_t read_buffer;
    uint8_t open_bus;

    /* Cartucho conectado */
    Cartridge *cartridge;

    /* Timing da PPU */
    uint16_t dot;
    uint16_t scanline;
    uint64_t frame;

    /* Estado de interrupção */
    bool nmi_pending;

} PPU;

/* Inicialização */
void ppu_init(PPU *ppu);

/* Conecta um cartucho à PPU */
void ppu_connect_cartridge(PPU *ppu, Cartridge *cartridge);

/* Acesso à memória interna da PPU */
uint8_t ppu_memory_read(PPU *ppu, uint16_t address);
void ppu_memory_write(PPU *ppu, uint16_t address, uint8_t value);

/* Acesso aos registradores pela CPU */
uint8_t ppu_cpu_read(PPU *ppu, uint16_t address);
void ppu_cpu_write(PPU *ppu, uint16_t address, uint8_t value);
/* Avança a PPU pela quantidade de dots informada */
void ppu_step(PPU *ppu, uint32_t dots);
/* Renderização do cenário */
void ppu_render_background(PPU *ppu);

void ppu_render_sprites(PPU *ppu);
void ppu_render_frame(PPU *ppu);

#endif
