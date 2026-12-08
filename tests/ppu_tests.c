
#include "ppu.h"
#include "cartridge.h"

#include <assert.h>
#include <stdio.h>

static void test_ppu_initialization(void) {
    PPU ppu;
    ppu_init(&ppu);

    assert(ppu.control == 0);
    assert(ppu.mask == 0);
    assert(ppu.status == 0);
    assert(ppu.oam_address == 0);
    assert(ppu.v == 0);
    assert(ppu.t == 0);
    assert(ppu.write_latch == false);

    printf("[OK] Inicializacao da PPU\n");
}

static void test_ppu_control(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_cpu_write(&ppu, 0x2000, 0x03);

    assert(ppu.control == 0x03);
    assert((ppu.t & 0x0C00) == 0x0C00);

    printf("[OK] Registrador PPUCTRL\n");
}

static void test_ppu_mask(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_cpu_write(&ppu, 0x2001, 0x1E);

    assert(ppu.mask == 0x1E);

    printf("[OK] Registrador PPUMASK\n");
}

static void test_ppu_status(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu.status = 0xE0;
    ppu.open_bus = 0x1B;

    uint8_t value = ppu_cpu_read(&ppu, 0x2002);

    assert(value == 0xFB);
    assert((ppu.status & 0x80) == 0);
    assert(ppu.write_latch == false);

    printf("[OK] Leitura e limpeza do PPUSTATUS\n");
}

static void test_oam(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_cpu_write(&ppu, 0x2003, 0x10);
    ppu_cpu_write(&ppu, 0x2004, 0x42);

    assert(ppu.oam[0x10] == 0x42);
    assert(ppu.oam_address == 0x11);

    printf("[OK] Escrita na OAM\n");
}

static void test_ppu_address_and_data(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_cpu_write(&ppu, 0x2006, 0x21);
    ppu_cpu_write(&ppu, 0x2006, 0x00);

    assert(ppu.v == 0x2100);

    ppu_cpu_write(&ppu, 0x2007, 0x55);

    assert(ppu.vram[0x100] == 0x55);
    assert(ppu.v == 0x2101);

    printf("[OK] Endereco e escrita PPUDATA\n");
}

static void test_ppu_register_mirroring(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_cpu_write(&ppu, 0x2008, 0x03);

    assert(ppu.control == 0x03);

    printf("[OK] Espelhamento dos registradores PPU\n");
}

static void test_chr_rom(void) {
    PPU ppu;
    Cartridge cartridge;
    uint8_t chr[8192] = {0};

    chr[0x100] = 0x42;

    cartridge = (Cartridge){0};
    cartridge.chr_memory = chr;
    cartridge.chr_memory_size = sizeof(chr);
    cartridge.chr_is_ram = false;

    ppu_init(&ppu);
    ppu_connect_cartridge(&ppu, &cartridge);

    assert(ppu_memory_read(&ppu, 0x0100) == 0x42);

    ppu_memory_write(&ppu, 0x0100, 0x99);

    assert(chr[0x100] == 0x42);

    printf("[OK] Leitura e protecao da CHR-ROM\n");
}

static void test_chr_ram(void) {
    PPU ppu;
    Cartridge cartridge;
    uint8_t chr[8192] = {0};

    cartridge = (Cartridge){0};
    cartridge.chr_memory = chr;
    cartridge.chr_memory_size = sizeof(chr);
    cartridge.chr_is_ram = true;

    ppu_init(&ppu);
    ppu_connect_cartridge(&ppu, &cartridge);

    ppu_memory_write(&ppu, 0x0100, 0x55);

    assert(chr[0x100] == 0x55);
    assert(ppu_memory_read(&ppu, 0x0100) == 0x55);

    printf("[OK] Leitura e escrita da CHR-RAM\n");
}

static void test_vertical_mirroring(void) {
    PPU ppu;
    Cartridge cartridge;

    cartridge = (Cartridge){0};
    cartridge.mirroring = MIRROR_VERTICAL;

    ppu_init(&ppu);
    ppu_connect_cartridge(&ppu, &cartridge);

    ppu_memory_write(&ppu, 0x2000, 0x42);

    assert(ppu_memory_read(&ppu, 0x2800) == 0x42);

    printf("[OK] Espelhamento vertical das Name Tables\n");
}

static void test_horizontal_mirroring(void) {
    PPU ppu;
    Cartridge cartridge;

    cartridge = (Cartridge){0};
    cartridge.mirroring = MIRROR_HORIZONTAL;

    ppu_init(&ppu);
    ppu_connect_cartridge(&ppu, &cartridge);

    ppu_memory_write(&ppu, 0x2000, 0x42);

    assert(ppu_memory_read(&ppu, 0x2400) == 0x42);

    printf("[OK] Espelhamento horizontal das Name Tables\n");
}

static void test_palette_mirroring(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_memory_write(&ppu, 0x3F00, 0x2A);

    assert(ppu_memory_read(&ppu, 0x3F10) == 0x2A);

    printf("[OK] Espelhamento das paletas\n");
}

/* =========================================================
 * TESTES DE ROLAGEM
 * ========================================================= */

/* Primeira e segunda escrita em PPUSCROLL. */
static void test_ppu_scroll_register(void) {
    PPU ppu;
    ppu_init(&ppu);

    /* Primeira escrita: coarse X = 5, fine X = 3. */
    ppu_cpu_write(&ppu, 0x2005, 0x2B);

    assert(ppu.fine_x == 3);
    assert((ppu.t & 0x001F) == 5);
    assert(ppu.write_latch == true);

    /* Segunda escrita: coarse Y = 22, fine Y = 6. */
    ppu_cpu_write(&ppu, 0x2005, 0xB6);

    assert(((ppu.t >> 5) & 0x001F) == 22);
    assert(((ppu.t >> 12) & 0x07) == 6);
    assert(ppu.write_latch == false);

    printf("[OK] Escritas horizontal e vertical em PPUSCROLL\n");
}

/* PPUCTRL deve selecionar os bits da Name Table em t. */
static void test_ppu_scroll_nametable_selection(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_cpu_write(&ppu, 0x2000, 0x03);

    assert((ppu.t & 0x0C00) == 0x0C00);

    ppu_cpu_write(&ppu, 0x2000, 0x01);

    assert((ppu.t & 0x0C00) == 0x0400);

    printf("[OK] Selecao de Name Table pela PPUCTRL\n");
}

/* A primeira escrita em PPUADDR define os bits altos. */
static void test_ppu_scroll_address_register(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_cpu_write(&ppu, 0x2006, 0x23);

    assert(ppu.write_latch == true);
    assert((ppu.t & 0x7F00) == 0x2300);

    ppu_cpu_write(&ppu, 0x2006, 0x45);

    assert(ppu.write_latch == false);
    assert(ppu.v == 0x2345);
    assert(ppu.t == 0x2345);

    printf("[OK] Escrita de endereco em PPUADDR\n");
}

/* Testa coarse X e a troca horizontal de Name Table. */
static void test_ppu_scroll_increment_x(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu.mask = 0x08;

    /* Coarse X = 31, Name Table horizontal = 0. */
    ppu.v = 0x001F;

    ppu_step(&ppu, 8);

    assert((ppu.v & 0x001F) == 0);
    assert((ppu.v & 0x0400) != 0);

    printf("[OK] Incremento horizontal e troca de Name Table\n");
}

/* Testa fine Y, coarse Y e a troca vertical de Name Table. */
static void test_ppu_scroll_increment_y(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu.mask = 0x08;

    /*
     * Fine Y = 7
     * Coarse Y = 29
     * Name Table vertical = 0
     */
    ppu.v = 0x73A0;

    ppu_step(&ppu, 256);

    assert((ppu.v & 0x7000) == 0);
    assert((ppu.v & 0x03E0) == 0);
    assert((ppu.v & 0x0800) != 0);

    printf("[OK] Incremento vertical e troca de Name Table\n");
}

/* Testa a transferência horizontal no dot 257. */
static void test_ppu_scroll_horizontal_copy(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu.mask = 0x08;

    ppu.t = 0x0415;
    ppu.v = 0x7BE0;

    ppu_step(&ppu, 257);

    assert((ppu.v & 0x041F) == (ppu.t & 0x041F));

    printf("[OK] Transferencia horizontal no dot 257\n");
}

/* Testa a transferência vertical nos dots 280 a 304. */
static void test_ppu_scroll_vertical_copy(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu.mask = 0x08;

    ppu.scanline = 261;
    ppu.dot = 279;

    ppu.t = 0x7BE0;
    ppu.v = 0x041F;

    ppu_step(&ppu, 1);

    assert((ppu.v & 0x7BE0) == (ppu.t & 0x7BE0));

    printf("[OK] Transferencia vertical na pre-renderizacao\n");
}

/* =========================================================
 * TESTES DE TEMPO
 * ========================================================= */

static void test_ppu_dot_timing(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_step(&ppu, 100);

    assert(ppu.dot == 100);
    assert(ppu.scanline == 0);
    assert(ppu.frame == 0);

    printf("[OK] Avanco dos dots da PPU\n");
}

static void test_ppu_scanline_timing(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_step(&ppu, 341);

    assert(ppu.dot == 0);
    assert(ppu.scanline == 1);
    assert(ppu.frame == 0);

    printf("[OK] Avanco das scanlines da PPU\n");
}

static void test_ppu_vblank_nmi(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_cpu_write(&ppu, 0x2000, 0x80);

    ppu_step(&ppu, (241 * 341) + 1);

    assert((ppu.status & 0x80) != 0);
    assert(ppu.nmi_pending == true);

    printf("[OK] VBlank e solicitacao de NMI\n");
}

static void test_ppu_frame_timing(void) {
    PPU ppu;
    ppu_init(&ppu);

    ppu_step(&ppu, 262 * 341);

    assert(ppu.frame == 1);
    assert(ppu.scanline == 0);
    assert(ppu.dot == 0);

    ppu.status = 0xE0;
    ppu_step(&ppu, (261 * 341) + 1);

    assert((ppu.status & 0xE0) == 0);

    printf("[OK] Final de quadro e limpeza na pre-renderizacao\n");
}

int main(void) {
    printf("=== NES Emulator - PPU Tests ===\n\n");

    test_ppu_initialization();
    test_ppu_control();
    test_ppu_mask();
    test_ppu_status();
    test_oam();
    test_ppu_address_and_data();
    test_ppu_register_mirroring();

    test_chr_rom();
    test_chr_ram();
    test_vertical_mirroring();
    test_horizontal_mirroring();
    test_palette_mirroring();

    test_ppu_scroll_register();
    test_ppu_scroll_nametable_selection();
    test_ppu_scroll_address_register();
    test_ppu_scroll_increment_x();
    test_ppu_scroll_increment_y();
    test_ppu_scroll_horizontal_copy();
    test_ppu_scroll_vertical_copy();

    test_ppu_dot_timing();
    test_ppu_scanline_timing();
    test_ppu_vblank_nmi();
    test_ppu_frame_timing();

    printf("\nTodos os testes da PPU passaram!\n");

    return 0;
}
