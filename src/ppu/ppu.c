
#include "ppu.h"
#include "cartridge.h"
#include "mapper.h"

#include <string.h>

#define PPU_DOTS_PER_SCANLINE 341
#define PPU_SCANLINES_PER_FRAME 262

#define PPU_VBLANK_SCANLINE 241
#define PPU_PRERENDER_SCANLINE 261

#include <stddef.h>
#include <stdint.h>

/* Inicializa a PPU */
void ppu_init(PPU *ppu) {
    memset(ppu, 0, sizeof(PPU));
}

/* Conecta um cartucho à PPU */
void ppu_connect_cartridge(PPU *ppu, Cartridge *cartridge) {
    ppu->cartridge = cartridge;
}

/* Calcula o endereço físico da Name Table */

static uint16_t ppu_nametable_address(PPU *ppu, uint16_t address) {
    uint16_t offset = (address - 0x2000) & 0x0FFF;

    uint16_t table = offset / 0x0400;
    uint16_t position = offset & 0x03FF;

    uint16_t physical_table;

    if (ppu->cartridge == NULL) {
        physical_table = table & 0x01;
    } else {
        switch (mapper_get_mirroring(ppu->cartridge)) {
            case MIRROR_VERTICAL:
                physical_table = table & 0x01;
                break;

            case MIRROR_HORIZONTAL:
                physical_table = table >> 1;
                break;

            case MIRROR_FOUR_SCREEN:
                physical_table = table;
                break;

            case MIRROR_SINGLE_SCREEN_LOWER:
                physical_table = 0;
                break;

            case MIRROR_SINGLE_SCREEN_UPPER:
                physical_table = 1;
                break;

            default:
                physical_table = table & 0x01;
                break;
        }
    }

    return physical_table * 0x0400 + position;
}


/* Calcula o índice físico da paleta */
static uint8_t ppu_palette_address(uint16_t address) {

    uint8_t index = address & 0x1F;

    /* Espelhamento das entradas de cor universal */
    if (index >= 0x10 && (index & 0x03) == 0) {
        index -= 0x10;
    }

    return index;
}

/* Lê a memória interna da PPU */
uint8_t ppu_memory_read(PPU *ppu, uint16_t address) {

    address &= 0x3FFF;

    /* Pattern Tables: acesso através do mapper. */
    if (address <= 0x1FFF) {
        uint8_t value = 0;

        if (ppu->cartridge != NULL) {
            mapper_ppu_read(
                ppu->cartridge,
                address,
                &value
            );
        }

        return value;
    }

    /* Name Tables */
    if (address >= 0x2000 && address <= 0x3EFF) {

        if (address >= 0x3000) {
            address -= 0x1000;
        }

        uint16_t physical =
            ppu_nametable_address(ppu, address);

        return ppu->vram[physical];
    }

    /* Paletas */
    if (address >= 0x3F00) {

        uint8_t index = ppu_palette_address(address);

        return ppu->palette[index];
    }

    return 0;
}

/* Escreve na memória interna da PPU */
void ppu_memory_write(PPU *ppu, uint16_t address, uint8_t value) {

    address &= 0x3FFF;

    /* Pattern Tables: acesso através do mapper. */
    if (address <= 0x1FFF) {
        if (ppu->cartridge != NULL) {
            mapper_ppu_write(
                ppu->cartridge,
                address,
                value
            );
        }

        return;
    }
    /* Name Tables */
    if (address >= 0x2000 && address <= 0x3EFF) {

        if (address >= 0x3000) {
            address -= 0x1000;
        }

        uint16_t physical =
            ppu_nametable_address(ppu, address);

        ppu->vram[physical] = value;
        return;
    }

    /* Paletas */
    if (address >= 0x3F00) {

        uint8_t index = ppu_palette_address(address);

        ppu->palette[index] = value & 0x3F;
    }
}

/* Lê um registrador da PPU */
uint8_t ppu_cpu_read(PPU *ppu, uint16_t address) {

    address = 0x2000 | (address & 0x0007);

    uint8_t value = ppu->open_bus;

    switch (address) {

        case 0x2002:
            /* PPUSTATUS */
            value = (ppu->status & 0xE0) |
                    (ppu->open_bus & 0x1F);

            ppu->status &= 0x7F;
            ppu->write_latch = false;
            break;

        case 0x2004:
            /* OAMDATA */
            value = ppu->oam[ppu->oam_address];
            break;

        case 0x2007: {
            /* PPUDATA */
            uint16_t memory_address = ppu->v & 0x3FFF;

            if (memory_address >= 0x3F00) {

                /* Paletas não utilizam o buffer normal */
                value = ppu_memory_read(ppu, memory_address);

                /* Atualiza o buffer com o endereço espelhado */
                ppu->read_buffer =
                    ppu_memory_read(ppu, memory_address - 0x1000);
            }
            else {

                value = ppu->read_buffer;

                ppu->read_buffer =
                    ppu_memory_read(ppu, memory_address);
            }

            if (ppu->control & 0x04) {
                ppu->v += 32;
            }
            else {
                ppu->v += 1;
            }

            ppu->v &= 0x7FFF;
            break;
        }

        default:
            break;
    }

    ppu->open_bus = value;

    return value;
}

/* Escreve em um registrador da PPU */
void ppu_cpu_write(PPU *ppu, uint16_t address, uint8_t value) {

    address = 0x2000 | (address & 0x0007);

    ppu->open_bus = value;

    switch (address) {

        case 0x2000:
            /* PPUCTRL */
            {
                bool old_nmi_enabled = (ppu->control & 0x80) != 0;

                ppu->control = value;

                ppu->t = (ppu->t & 0xF3FF) |
                         ((uint16_t)(value & 0x03) << 10);

                /* Habilitar NMI durante VBlank também gera interrupção */
                if (!old_nmi_enabled &&
                    (value & 0x80) &&
                    (ppu->status & 0x80)) {

                    ppu->nmi_pending = true;
                }
            }
            break;

        case 0x2001:
            /* PPUMASK */
            ppu->mask = value;
            break;

        case 0x2003:
            /* OAMADDR */
            ppu->oam_address = value;
            break;

        case 0x2004:
            /* OAMDATA */
            ppu->oam[ppu->oam_address] = value;
            ppu->oam_address++;
            break;


        case 0x2005:
            /* PPUSCROLL */
            if (!ppu->write_latch) {

                /* Primeira escrita: scrolling horizontal */
                ppu->fine_x = value & 0x07;

                ppu->t = (ppu->t & 0x7FE0) |
                        (value >> 3);

                ppu->write_latch = true;
            }
            else {

                /* Segunda escrita: scrolling vertical */
                ppu->t = (ppu->t & 0x0C1F) |
                        ((uint16_t)(value & 0xF8) << 2) |
                        ((uint16_t)(value & 0x07) << 12);

                ppu->write_latch = false;
            }
            break;


        case 0x2006:
            /* PPUADDR */
            if (!ppu->write_latch) {

                ppu->t = (ppu->t & 0x00FF) |
                         ((uint16_t)(value & 0x3F) << 8);

                ppu->write_latch = true;
            }
            else {

                ppu->t = (ppu->t & 0x7F00) | value;
                ppu->v = ppu->t;

                ppu->write_latch = false;
            }
            break;

        case 0x2007:
            /* PPUDATA */
            ppu_memory_write(ppu, ppu->v, value);

            if (ppu->control & 0x04) {
                ppu->v += 32;
            }
            else {
                ppu->v += 1;
            }

            ppu->v &= 0x7FFF;
            break;

        default:
            break;
    }
}

/* Incrementa o scrolling horizontal (coarse X). */
static void ppu_increment_x(PPU *ppu) {
    if ((ppu->v & 0x001F) == 31) {
        ppu->v &= ~0x001F;
        ppu->v ^= 0x0400;
    } else {
        ppu->v++;
    }
}

/* Incrementa o scrolling vertical (fine Y / coarse Y). */
static void ppu_increment_y(PPU *ppu) {
    if ((ppu->v & 0x7000) != 0x7000) {
        ppu->v += 0x1000;
        return;
    }

    ppu->v &= ~0x7000;

    int coarse_y = (ppu->v & 0x03E0) >> 5;

    if (coarse_y == 29) {
        coarse_y = 0;
        ppu->v ^= 0x0800;
    } else if (coarse_y == 31) {
        coarse_y = 0;
    } else {
        coarse_y++;
    }

    ppu->v = (ppu->v & ~0x03E0) |
             ((uint16_t)coarse_y << 5);
}

/* Copia os bits horizontais de t para v. */
static void ppu_copy_horizontal(PPU *ppu) {
    ppu->v = (ppu->v & ~0x041F) |
             (ppu->t & 0x041F);
}

/* Copia os bits verticais de t para v. */
static void ppu_copy_vertical(PPU *ppu) {
    ppu->v = (ppu->v & ~0x7BE0) |
             (ppu->t & 0x7BE0);
}


/* Declaração antecipada: a paleta de cores está abaixo. */
static void ppu_render_pixel(PPU *ppu, uint16_t x, uint16_t y);

/* Desloca os quatro registradores do cenário. */
static void ppu_shift_background(PPU *ppu) {
    ppu->bg_pattern_shift_low <<= 1;
    ppu->bg_pattern_shift_high <<= 1;

    ppu->bg_attribute_shift_low <<= 1;
    ppu->bg_attribute_shift_high <<= 1;
}

/* Carrega o próximo tile nos oito bits inferiores. */
static void ppu_load_background_shifters(PPU *ppu) {
    ppu->bg_pattern_shift_low =
        (ppu->bg_pattern_shift_low & 0xFF00) |
        ppu->bg_next_tile_low;

    ppu->bg_pattern_shift_high =
        (ppu->bg_pattern_shift_high & 0xFF00) |
        ppu->bg_next_tile_high;

    ppu->bg_attribute_shift_low =
        (ppu->bg_attribute_shift_low & 0xFF00) |
        ((ppu->bg_next_tile_attribute & 0x01) ? 0xFF : 0x00);

    ppu->bg_attribute_shift_high =
        (ppu->bg_attribute_shift_high & 0xFF00) |
        ((ppu->bg_next_tile_attribute & 0x02) ? 0xFF : 0x00);
}

/* Busca o índice do próximo tile na Name Table. */
static void ppu_fetch_nametable(PPU *ppu) {
    uint16_t address = 0x2000 | (ppu->v & 0x0FFF);

    ppu->bg_next_tile_id =
        ppu_memory_read(ppu, address);
}

/* Busca os atributos do próximo tile. */
static void ppu_fetch_attribute(PPU *ppu) {
    uint16_t address =
        0x23C0 |
        (ppu->v & 0x0C00) |
        ((ppu->v >> 4) & 0x0038) |
        ((ppu->v >> 2) & 0x0007);

    uint8_t attribute =
        ppu_memory_read(ppu, address);

    uint8_t shift =
        ((ppu->v >> 4) & 0x04) |
        (ppu->v & 0x02);

    ppu->bg_next_tile_attribute =
        (attribute >> shift) & 0x03;
}

/* Busca o primeiro plano de bits do tile. */
static void ppu_fetch_pattern_low(PPU *ppu) {
    uint16_t pattern_base =
        (ppu->control & 0x10) ? 0x1000 : 0x0000;

    uint16_t fine_y = (ppu->v >> 12) & 0x07;

    uint16_t address =
        pattern_base +
        (uint16_t)ppu->bg_next_tile_id * 16 +
        fine_y;

    ppu->bg_next_tile_low =
        ppu_memory_read(ppu, address);
}

/* Busca o segundo plano de bits do tile. */
static void ppu_fetch_pattern_high(PPU *ppu) {
    uint16_t pattern_base =
        (ppu->control & 0x10) ? 0x1000 : 0x0000;

    uint16_t fine_y = (ppu->v >> 12) & 0x07;

    uint16_t address =
        pattern_base +
        (uint16_t)ppu->bg_next_tile_id * 16 +
        fine_y + 8;

    ppu->bg_next_tile_high =
        ppu_memory_read(ppu, address);
}

/* Executa a etapa correspondente ao dot atual. */


static void ppu_background_pipeline(PPU *ppu) {
    uint16_t dot = ppu->dot;

    if ((dot >= 2 && dot <= 257) ||
        (dot >= 322 && dot <= 337)) {

        ppu_shift_background(ppu);
    }

    /*
     * As buscas seguem a sequência de oito dots.
     */
    switch ((dot - 1) & 0x07) {

        case 0:
            ppu_load_background_shifters(ppu);
            ppu_fetch_nametable(ppu);
            break;

        case 2:
            ppu_fetch_attribute(ppu);
            break;

        case 4:
            ppu_fetch_pattern_low(ppu);
            break;

        case 6:
            ppu_fetch_pattern_high(ppu);
            break;
    }
}



static void ppu_render_sprites_scanline(PPU *ppu, int screen_y);

void ppu_step(PPU *ppu, uint32_t dots) {
    if (ppu == NULL) {
        return;
    }

    while (dots > 0) {
        ppu->dot++;
        dots--;

        if (ppu->dot >= PPU_DOTS_PER_SCANLINE) {
            ppu->dot = 0;
            ppu->scanline++;

            if (ppu->scanline >= PPU_SCANLINES_PER_FRAME) {
                ppu->scanline = 0;
                ppu->frame++;
            }
        }

        /* Início do VBlank. */
        if (ppu->scanline == PPU_VBLANK_SCANLINE &&
            ppu->dot == 1) {

            ppu->status |= 0x80;

            if (ppu->control & 0x80) {
                ppu->nmi_pending = true;
            }
        }

        /* Início da pré-renderização. */
        if (ppu->scanline == PPU_PRERENDER_SCANLINE &&
            ppu->dot == 1) {

            ppu->status &= 0x1F;
        }

        bool rendering_enabled =
            (ppu->mask & 0x18) != 0;

        /*
         * Produz um pixel durante cada dot visível.
         * O pixel é desenhado antes do deslocamento
         * dos registradores do pipeline.
         */
        if (ppu->scanline < 240 &&
            ppu->dot >= 1 &&
            ppu->dot <= 256) {

            ppu_render_pixel(
                ppu,
                ppu->dot - 1,
                ppu->scanline
            );
        }

        if (!rendering_enabled) {
            continue;
        }

        /* Captura auxiliar do estado de scroll. */
        if (ppu->scanline < 240 && ppu->dot == 1) {
            ppu->scanline_v[ppu->scanline] = ppu->v;
            ppu->scanline_fine_x[ppu->scanline] =
                ppu->fine_x;
        }

        bool rendering_scanline =
            ppu->scanline < 240 ||
            ppu->scanline == PPU_PRERENDER_SCANLINE;

        if (rendering_scanline &&
            ((ppu->dot >= 1 && ppu->dot <= 257) ||
            (ppu->dot >= 321 && ppu->dot <= 337))) {

            ppu_background_pipeline(ppu);

            if ((ppu->dot & 0x07) == 0) {
                ppu_increment_x(ppu);
            }
        }

        if (rendering_scanline &&
            (ppu->dot == 337 || ppu->dot == 339)) {

            ppu_fetch_nametable(ppu);
        }

        if (rendering_scanline && ppu->dot == 256) {

            /*
            * A linha já teve seus pixels de cenário produzidos.
            * Agora desenhamos os sprites dessa mesma linha.
            */
            if (ppu->scanline < 240) {
                ppu_render_sprites_scanline(
                    ppu,
                    ppu->scanline
                );
            }

            ppu_increment_y(ppu);
        }

        /* Copia horizontal de t para v. */
        if (rendering_scanline && ppu->dot == 257) {
            ppu_copy_horizontal(ppu);
        }

        /* Copia vertical durante a pré-renderização. */
        if (ppu->scanline == PPU_PRERENDER_SCANLINE &&
            ppu->dot >= 280 &&
            ppu->dot <= 304) {

            ppu_copy_vertical(ppu);
        }
    }
}


#define NES_WIDTH 256
#define NES_HEIGHT 240

/*
 * Paleta de cores aproximada do NES.
 * Valores no formato ARGB8888.
 */
static const uint32_t nes_colors[64] = {
    0xFF666666, 0xFF002A88, 0xFF1412A7, 0xFF3B00A4,
    0xFF5C007E, 0xFF6E0040, 0xFF6C0600, 0xFF561D00,
    0xFF333500, 0xFF0B4800, 0xFF005200, 0xFF004F08,
    0xFF00404D, 0xFF000000, 0xFF000000, 0xFF000000,

    0xFFADADAD, 0xFF155FD9, 0xFF4240FF, 0xFF7527FE,
    0xFFA01ACC, 0xFFB71E7B, 0xFFB53120, 0xFF994E00,
    0xFF6B6D00, 0xFF388700, 0xFF0C9300, 0xFF008F32,
    0xFF007C8D, 0xFF000000, 0xFF000000, 0xFF000000,

    0xFFFFFEFF, 0xFF64B0FF, 0xFF9290FF, 0xFFC676FF,
    0xFFF36AFF, 0xFFFE6ECC, 0xFFFE8170, 0xFFEA9E22,
    0xFFBCBE00, 0xFF88D800, 0xFF5CE430, 0xFF45E082,
    0xFF48CDDE, 0xFF4F4F4F, 0xFF000000, 0xFF000000,

    0xFFFFFEFF, 0xFFC0DFFF, 0xFFD3D2FF, 0xFFE8C8FF,
    0xFFFBC2FF, 0xFFFEC4EA, 0xFFFECCC5, 0xFFF7D8A5,
    0xFFE4E594, 0xFFCFEF96, 0xFFBDF4AB, 0xFFB3F3CC,
    0xFFB5EBF2, 0xFFB8B8B8, 0xFF000000, 0xFF000000
};

static uint8_t ppu_get_sprite_pixel(
    PPU *ppu,
    uint8_t tile,
    int x,
    int y,
    bool flip_horizontal,
    bool flip_vertical
);

static void ppu_render_pixel(
    PPU *ppu,
    uint16_t x,
    uint16_t y
) {
    if (x >= NES_WIDTH || y >= NES_HEIGHT) {
        return;
    }

    int index = y * NES_WIDTH + x;

    uint8_t universal_color =
        ppu_memory_read(ppu, 0x3F00) & 0x3F;

    uint8_t pixel = 0;
    uint8_t palette = 0;

    bool background_enabled =
        (ppu->mask & 0x08) != 0;

    bool left_background_enabled =
        (ppu->mask & 0x02) != 0;

    if (background_enabled &&
        (x >= 8 || left_background_enabled)) {

        uint8_t fine_x = ppu->fine_x;

        uint16_t mux =
            (uint16_t)(0x8000 >> fine_x);

        uint8_t bit_low =
            (ppu->bg_pattern_shift_low & mux) != 0;

        uint8_t bit_high =
            (ppu->bg_pattern_shift_high & mux) != 0;

        pixel = bit_low | (bit_high << 1);

        uint8_t attribute_low =
            (ppu->bg_attribute_shift_low & mux) != 0;

        uint8_t attribute_high =
            (ppu->bg_attribute_shift_high & mux) != 0;

        palette =
            attribute_low | (attribute_high << 1);
    }

    ppu->background_opaque[index] =
        background_enabled && pixel != 0 &&
        (x >= 8 || left_background_enabled);
    
    /*
 * Detecta Sprite 0 Hit no momento exato
 * em que o pixel é produzido.
 */
if ((ppu->mask & 0x18) == 0x18 &&
    x < 255 &&
    (x >= 8 || (ppu->mask & 0x06) == 0x06)) {

    int sprite_y = ppu->oam[0] + 1;
    int sprite_x = ppu->oam[3];

    int sprite_height =
        (ppu->control & 0x20) ? 16 : 8;

    if ((int)y >= sprite_y &&
        (int)y < sprite_y + sprite_height &&
        (int)x >= sprite_x &&
        (int)x < sprite_x + 8 &&
        ppu->background_opaque[index]) {

        uint8_t attributes = ppu->oam[2];

        uint8_t sprite_pixel = ppu_get_sprite_pixel(
            ppu,
            ppu->oam[1],
            (int)x - sprite_x,
            (int)y - sprite_y,
            (attributes & 0x40) != 0,
            (attributes & 0x80) != 0
        );

        if (sprite_pixel != 0) {
            ppu->status |= 0x40;
        }
    }
}

    uint8_t color_index = universal_color;

    if (pixel != 0) {
        uint16_t palette_address =
            0x3F00 + palette * 4 + pixel;

        color_index =
            ppu_memory_read(ppu, palette_address) & 0x3F;
    }

    ppu->framebuffer[index] =
        nes_colors[color_index];
}

void ppu_render_background(PPU *ppu) {
    (void)ppu;
}


static uint8_t ppu_get_sprite_pixel(
    PPU *ppu,
    uint8_t tile,
    int x,
    int y,
    bool flip_horizontal,
    bool flip_vertical
) {
    int height = (ppu->control & 0x20) ? 16 : 8;

    if (flip_horizontal) {
        x = 7 - x;
    }

    if (flip_vertical) {
        y = height - 1 - y;
    }

    uint16_t pattern_base;
    uint16_t tile_address;

    if (height == 8) {

        pattern_base =
            (ppu->control & 0x08) ? 0x1000 : 0x0000;

        tile_address =
            pattern_base + (uint16_t)tile * 16;

    } else {

        /* Em 8x16, o bit 0 escolhe a tabela de padrões. */
        pattern_base = (tile & 0x01) ? 0x1000 : 0x0000;

        /* Os dois tiles formam um único sprite. */
        tile &= 0xFE;

        if (y >= 8) {
            tile++;
            y -= 8;
        }

        tile_address =
            pattern_base + (uint16_t)tile * 16;
    }

    uint8_t plane0 =
        ppu_memory_read(ppu, tile_address + y);

    uint8_t plane1 =
        ppu_memory_read(ppu, tile_address + y + 8);

    uint8_t bit = (uint8_t)(7 - x);

    return ((plane0 >> bit) & 1) |
           (((plane1 >> bit) & 1) << 1);
}



/*
 * Renderiza os sprites de uma única scanline.
 */
static void ppu_render_sprites_scanline(
    PPU *ppu,
    int screen_y
) {
    if (ppu == NULL || screen_y < 0 || screen_y >= 240) {
        return;
    }

    if (!(ppu->mask & 0x10)) {
        return;
    }

    int sprite_height =
        (ppu->control & 0x20) ? 16 : 8;

    int selected[8];
    int selected_count = 0;
    int sprites_on_line = 0;

    /* Seleciona os primeiros oito sprites da linha. */
    for (int i = 0; i < 64; i++) {

        int base = i * 4;
        int sprite_y = ppu->oam[base] + 1;

        if (screen_y < sprite_y ||
            screen_y >= sprite_y + sprite_height) {
            continue;
        }

        sprites_on_line++;

        if (selected_count < 8) {
            selected[selected_count++] = i;
        }
    }

    if (sprites_on_line > 8) {
        ppu->status |= 0x20;
    }

    /* Desenha do último selecionado ao primeiro. */
    for (int s = selected_count - 1; s >= 0; s--) {

        int sprite_index = selected[s];
        int base = sprite_index * 4;

        int sprite_y = ppu->oam[base] + 1;

        uint8_t tile = ppu->oam[base + 1];
        uint8_t attributes = ppu->oam[base + 2];
        int sprite_x = ppu->oam[base + 3];

        uint8_t palette = attributes & 0x03;

        bool behind_background =
            (attributes & 0x20) != 0;

        bool flip_horizontal =
            (attributes & 0x40) != 0;

        bool flip_vertical =
            (attributes & 0x80) != 0;

        int row = screen_y - sprite_y;

        for (int column = 0; column < 8; column++) {

            int screen_x = sprite_x + column;

            if (screen_x < 0 || screen_x >= 256) {
                continue;
            }

            if (screen_x < 8 && !(ppu->mask & 0x04)) {
                continue;
            }

            uint8_t pixel = ppu_get_sprite_pixel(
                ppu,
                tile,
                column,
                row,
                flip_horizontal,
                flip_vertical
            );

            if (pixel == 0) {
                continue;
            }

            int framebuffer_index =
                screen_y * 256 + screen_x;

            bool background_pixel =
                ppu->background_opaque[framebuffer_index];

            if (behind_background && background_pixel) {
                continue;
            }

            uint16_t palette_address =
                0x3F10 + palette * 4 + pixel;

            uint8_t color_index =
                ppu_memory_read(
                    ppu,
                    palette_address
                ) & 0x3F;

            ppu->framebuffer[framebuffer_index] =
                nes_colors[color_index];
        }
    }
}


void ppu_render_sprites(PPU *ppu) {

    if (ppu == NULL) {
        return;
    }

    for (int y = 0; y < 240; y++) {
        ppu_render_sprites_scanline(ppu, y);
    }
}



void ppu_render_frame(PPU *ppu) {
    (void)ppu;
}


