
#include "cpu.h"

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

/* ============================================================
   MODOS DE ENDERECAMENTO
   ============================================================ */

typedef enum {
    AM_IMPLIED,
    AM_ACCUMULATOR,
    AM_IMMEDIATE,
    AM_ZERO_PAGE,
    AM_ZERO_PAGE_X,
    AM_ZERO_PAGE_Y,
    AM_ABSOLUTE,
    AM_ABSOLUTE_X,
    AM_ABSOLUTE_Y,
    AM_INDIRECT,
    AM_INDIRECT_X,
    AM_INDIRECT_Y,
    AM_RELATIVE
} AddressMode;

/* ============================================================
   OPERAÇÕES
   ============================================================ */

typedef enum {
    OP_NOP,
    OP_BRK,
    OP_ORA,
    OP_AND,
    OP_EOR,
    OP_ADC,
    OP_STA,
    OP_LDA,
    OP_CMP,
    OP_SBC,
    OP_ASL,
    OP_ROL,
    OP_LSR,
    OP_ROR,
    OP_STX,
    OP_LDX,
    OP_DEC,
    OP_INC,
    OP_BIT,
    OP_JMP,
    OP_JSR,
    OP_RTS,
    OP_RTI,
    OP_STY,
    OP_LDY,
    OP_CPY,
    OP_CPX,
    OP_BRANCH,
    OP_CLC,
    OP_SEC,
    OP_CLI,
    OP_SEI,
    OP_CLV,
    OP_CLD,
    OP_SED,
    OP_TAX,
    OP_TAY,
    OP_TXA,
    OP_TYA,
    OP_TSX,
    OP_TXS,
    OP_DEX,
    OP_DEY,
    OP_INX,
    OP_INY,
    OP_PHA,
    OP_PHP,
    OP_PLA,
    OP_PLP,

    /* Não oficiais estáveis */
    OP_SLO,
    OP_RLA,
    OP_SRE,
    OP_RRA,
    OP_SAX,
    OP_LAX,
    OP_DCP,
    OP_ISC,
    OP_ANC,
    OP_ALR,
    OP_ARR,
    OP_AXS,
    OP_KIL
} Operation;

typedef struct {
    Operation operation;
    AddressMode mode;
    uint8_t cycles;
    bool page_penalty;
} Instruction;

/* ============================================================
   TABELA DE INSTRUÇÕES
   ============================================================ */

/*
 * Os códigos não descritos na tabela são tratados como NOP
 * aproximados. Os NOPs conhecidos recebem seus modos e ciclos.
 *
 * Os códigos KIL/JAM são identificados separadamente.
 */

#define I(code, op, mode, cyc, page) \
    [code] = { op, mode, cyc, page }

static const Instruction instructions[256] = {

    /* 0x00 */
    I(0x00, OP_BRK, AM_IMPLIED, 7, false),
    I(0x01, OP_ORA, AM_INDIRECT_X, 6, false),
    I(0x05, OP_ORA, AM_ZERO_PAGE, 3, false),
    I(0x06, OP_ASL, AM_ZERO_PAGE, 5, false),
    I(0x08, OP_PHP, AM_IMPLIED, 3, false),
    I(0x09, OP_ORA, AM_IMMEDIATE, 2, false),
    I(0x0A, OP_ASL, AM_ACCUMULATOR, 2, false),
    I(0x0D, OP_ORA, AM_ABSOLUTE, 4, false),
    I(0x0E, OP_ASL, AM_ABSOLUTE, 6, false),

    /* 0x10 */
    I(0x10, OP_BRANCH, AM_RELATIVE, 2, false),
    I(0x11, OP_ORA, AM_INDIRECT_Y, 5, true),
    I(0x15, OP_ORA, AM_ZERO_PAGE_X, 4, false),
    I(0x16, OP_ASL, AM_ZERO_PAGE_X, 6, false),
    I(0x18, OP_CLC, AM_IMPLIED, 2, false),
    I(0x19, OP_ORA, AM_ABSOLUTE_Y, 4, true),
    I(0x1D, OP_ORA, AM_ABSOLUTE_X, 4, true),
    I(0x1E, OP_ASL, AM_ABSOLUTE_X, 7, false),

    /* 0x20 */
    I(0x20, OP_JSR, AM_ABSOLUTE, 6, false),
    I(0x21, OP_AND, AM_INDIRECT_X, 6, false),
    I(0x24, OP_BIT, AM_ZERO_PAGE, 3, false),
    I(0x25, OP_AND, AM_ZERO_PAGE, 3, false),
    I(0x26, OP_ROL, AM_ZERO_PAGE, 5, false),
    I(0x28, OP_PLP, AM_IMPLIED, 4, false),
    I(0x29, OP_AND, AM_IMMEDIATE, 2, false),
    I(0x2A, OP_ROL, AM_ACCUMULATOR, 2, false),
    I(0x2C, OP_BIT, AM_ABSOLUTE, 4, false),
    I(0x2D, OP_AND, AM_ABSOLUTE, 4, false),
    I(0x2E, OP_ROL, AM_ABSOLUTE, 6, false),

    /* 0x30 */
    I(0x30, OP_BRANCH, AM_RELATIVE, 2, false),
    I(0x31, OP_AND, AM_INDIRECT_Y, 5, true),
    I(0x35, OP_AND, AM_ZERO_PAGE_X, 4, false),
    I(0x36, OP_ROL, AM_ZERO_PAGE_X, 6, false),
    I(0x38, OP_SEC, AM_IMPLIED, 2, false),
    I(0x39, OP_AND, AM_ABSOLUTE_Y, 4, true),
    I(0x3D, OP_AND, AM_ABSOLUTE_X, 4, true),
    I(0x3E, OP_ROL, AM_ABSOLUTE_X, 7, false),

    /* 0x40 */
    I(0x40, OP_RTI, AM_IMPLIED, 6, false),
    I(0x41, OP_EOR, AM_INDIRECT_X, 6, false),
    I(0x45, OP_EOR, AM_ZERO_PAGE, 3, false),
    I(0x46, OP_LSR, AM_ZERO_PAGE, 5, false),
    I(0x48, OP_PHA, AM_IMPLIED, 3, false),
    I(0x49, OP_EOR, AM_IMMEDIATE, 2, false),
    I(0x4A, OP_LSR, AM_ACCUMULATOR, 2, false),
    I(0x4C, OP_JMP, AM_ABSOLUTE, 3, false),
    I(0x4D, OP_EOR, AM_ABSOLUTE, 4, false),
    I(0x4E, OP_LSR, AM_ABSOLUTE, 6, false),

    /* 0x50 */
    I(0x50, OP_BRANCH, AM_RELATIVE, 2, false),
    I(0x51, OP_EOR, AM_INDIRECT_Y, 5, true),
    I(0x55, OP_EOR, AM_ZERO_PAGE_X, 4, false),
    I(0x56, OP_LSR, AM_ZERO_PAGE_X, 6, false),
    I(0x58, OP_CLI, AM_IMPLIED, 2, false),
    I(0x59, OP_EOR, AM_ABSOLUTE_Y, 4, true),
    I(0x5D, OP_EOR, AM_ABSOLUTE_X, 4, true),
    I(0x5E, OP_LSR, AM_ABSOLUTE_X, 7, false),

    /* 0x60 */
    I(0x60, OP_RTS, AM_IMPLIED, 6, false),
    I(0x61, OP_ADC, AM_INDIRECT_X, 6, false),
    I(0x65, OP_ADC, AM_ZERO_PAGE, 3, false),
    I(0x66, OP_ROR, AM_ZERO_PAGE, 5, false),
    I(0x68, OP_PLA, AM_IMPLIED, 4, false),
    I(0x69, OP_ADC, AM_IMMEDIATE, 2, false),
    I(0x6A, OP_ROR, AM_ACCUMULATOR, 2, false),
    I(0x6C, OP_JMP, AM_INDIRECT, 5, false),
    I(0x6D, OP_ADC, AM_ABSOLUTE, 4, false),
    I(0x6E, OP_ROR, AM_ABSOLUTE, 6, false),

    /* 0x70 */
    I(0x70, OP_BRANCH, AM_RELATIVE, 2, false),
    I(0x71, OP_ADC, AM_INDIRECT_Y, 5, true),
    I(0x75, OP_ADC, AM_ZERO_PAGE_X, 4, false),
    I(0x76, OP_ROR, AM_ZERO_PAGE_X, 6, false),
    I(0x78, OP_SEI, AM_IMPLIED, 2, false),
    I(0x79, OP_ADC, AM_ABSOLUTE_Y, 4, true),
    I(0x7D, OP_ADC, AM_ABSOLUTE_X, 4, true),
    I(0x7E, OP_ROR, AM_ABSOLUTE_X, 7, false),

    /* 0x80 */
    I(0x81, OP_STA, AM_INDIRECT_X, 6, false),
    I(0x84, OP_STY, AM_ZERO_PAGE, 3, false),
    I(0x85, OP_STA, AM_ZERO_PAGE, 3, false),
    I(0x86, OP_STX, AM_ZERO_PAGE, 3, false),
    I(0x88, OP_DEY, AM_IMPLIED, 2, false),
    I(0x8A, OP_TXA, AM_IMPLIED, 2, false),
    I(0x8C, OP_STY, AM_ABSOLUTE, 4, false),
    I(0x8D, OP_STA, AM_ABSOLUTE, 4, false),
    I(0x8E, OP_STX, AM_ABSOLUTE, 4, false),

    /* 0x90 */
    I(0x90, OP_BRANCH, AM_RELATIVE, 2, false),
    I(0x91, OP_STA, AM_INDIRECT_Y, 6, false),
    I(0x94, OP_STY, AM_ZERO_PAGE_X, 4, false),
    I(0x95, OP_STA, AM_ZERO_PAGE_X, 4, false),
    I(0x96, OP_STX, AM_ZERO_PAGE_Y, 4, false),
    I(0x98, OP_TYA, AM_IMPLIED, 2, false),
    I(0x99, OP_STA, AM_ABSOLUTE_Y, 5, false),
    I(0x9A, OP_TXS, AM_IMPLIED, 2, false),
    I(0x9D, OP_STA, AM_ABSOLUTE_X, 5, false),

    /* 0xA0 */
    I(0xA0, OP_LDY, AM_IMMEDIATE, 2, false),
    I(0xA1, OP_LDA, AM_INDIRECT_X, 6, false),
    I(0xA2, OP_LDX, AM_IMMEDIATE, 2, false),
    I(0xA4, OP_LDY, AM_ZERO_PAGE, 3, false),
    I(0xA5, OP_LDA, AM_ZERO_PAGE, 3, false),
    I(0xA6, OP_LDX, AM_ZERO_PAGE, 3, false),
    I(0xA8, OP_TAY, AM_IMPLIED, 2, false),
    I(0xA9, OP_LDA, AM_IMMEDIATE, 2, false),
    I(0xAA, OP_TAX, AM_IMPLIED, 2, false),
    I(0xAC, OP_LDY, AM_ABSOLUTE, 4, false),
    I(0xAD, OP_LDA, AM_ABSOLUTE, 4, false),
    I(0xAE, OP_LDX, AM_ABSOLUTE, 4, false),

    /* 0xB0 */
    I(0xB0, OP_BRANCH, AM_RELATIVE, 2, false),
    I(0xB1, OP_LDA, AM_INDIRECT_Y, 5, true),
    I(0xB4, OP_LDY, AM_ZERO_PAGE_X, 4, false),
    I(0xB5, OP_LDA, AM_ZERO_PAGE_X, 4, false),
    I(0xB6, OP_LDX, AM_ZERO_PAGE_Y, 4, false),
    I(0xB8, OP_CLV, AM_IMPLIED, 2, false),
    I(0xB9, OP_LDA, AM_ABSOLUTE_Y, 4, true),
    I(0xBA, OP_TSX, AM_IMPLIED, 2, false),
    I(0xBC, OP_LDY, AM_ABSOLUTE_X, 4, true),
    I(0xBD, OP_LDA, AM_ABSOLUTE_X, 4, true),
    I(0xBE, OP_LDX, AM_ABSOLUTE_Y, 4, true),

    /* 0xC0 */
    I(0xC0, OP_CPY, AM_IMMEDIATE, 2, false),
    I(0xC1, OP_CMP, AM_INDIRECT_X, 6, false),
    I(0xC4, OP_CPY, AM_ZERO_PAGE, 3, false),
    I(0xC5, OP_CMP, AM_ZERO_PAGE, 3, false),
    I(0xC6, OP_DEC, AM_ZERO_PAGE, 5, false),
    I(0xC8, OP_INY, AM_IMPLIED, 2, false),
    I(0xC9, OP_CMP, AM_IMMEDIATE, 2, false),
    I(0xCA, OP_DEX, AM_IMPLIED, 2, false),
    I(0xCC, OP_CPY, AM_ABSOLUTE, 4, false),
    I(0xCD, OP_CMP, AM_ABSOLUTE, 4, false),
    I(0xCE, OP_DEC, AM_ABSOLUTE, 6, false),

    /* 0xD0 */
    I(0xD0, OP_BRANCH, AM_RELATIVE, 2, false),
    I(0xD1, OP_CMP, AM_INDIRECT_Y, 5, true),
    I(0xD5, OP_CMP, AM_ZERO_PAGE_X, 4, false),
    I(0xD6, OP_DEC, AM_ZERO_PAGE_X, 6, false),
    I(0xD8, OP_CLD, AM_IMPLIED, 2, false),
    I(0xD9, OP_CMP, AM_ABSOLUTE_Y, 4, true),
    I(0xDD, OP_CMP, AM_ABSOLUTE_X, 4, true),
    I(0xDE, OP_DEC, AM_ABSOLUTE_X, 7, false),

    /* 0xE0 */
    I(0xE0, OP_CPX, AM_IMMEDIATE, 2, false),
    I(0xE1, OP_SBC, AM_INDIRECT_X, 6, false),
    I(0xE4, OP_CPX, AM_ZERO_PAGE, 3, false),
    I(0xE5, OP_SBC, AM_ZERO_PAGE, 3, false),
    I(0xE6, OP_INC, AM_ZERO_PAGE, 5, false),
    I(0xE8, OP_INX, AM_IMPLIED, 2, false),
    I(0xE9, OP_SBC, AM_IMMEDIATE, 2, false),
    I(0xEA, OP_NOP, AM_IMPLIED, 2, false),
    I(0xEC, OP_CPX, AM_ABSOLUTE, 4, false),
    I(0xED, OP_SBC, AM_ABSOLUTE, 4, false),
    I(0xEE, OP_INC, AM_ABSOLUTE, 6, false),

    /* 0xF0 */
    I(0xF0, OP_BRANCH, AM_RELATIVE, 2, false),
    I(0xF1, OP_SBC, AM_INDIRECT_Y, 5, true),
    I(0xF5, OP_SBC, AM_ZERO_PAGE_X, 4, false),
    I(0xF6, OP_INC, AM_ZERO_PAGE_X, 6, false),
    I(0xF8, OP_SED, AM_IMPLIED, 2, false),
    I(0xF9, OP_SBC, AM_ABSOLUTE_Y, 4, true),
    I(0xFD, OP_SBC, AM_ABSOLUTE_X, 4, true),
    I(0xFE, OP_INC, AM_ABSOLUTE_X, 7, false),

    /* NOPs não oficiais */
    I(0x1A, OP_NOP, AM_IMPLIED, 2, false),
    I(0x3A, OP_NOP, AM_IMPLIED, 2, false),
    I(0x5A, OP_NOP, AM_IMPLIED, 2, false),
    I(0x7A, OP_NOP, AM_IMPLIED, 2, false),
    I(0xDA, OP_NOP, AM_IMPLIED, 2, false),
    I(0xFA, OP_NOP, AM_IMPLIED, 2, false),

    I(0x80, OP_NOP, AM_IMMEDIATE, 2, false),
    I(0x82, OP_NOP, AM_IMMEDIATE, 2, false),
    I(0x89, OP_NOP, AM_IMMEDIATE, 2, false),
    I(0xC2, OP_NOP, AM_IMMEDIATE, 2, false),
    I(0xE2, OP_NOP, AM_IMMEDIATE, 2, false),

    I(0x04, OP_NOP, AM_ZERO_PAGE, 3, false),
    I(0x44, OP_NOP, AM_ZERO_PAGE, 3, false),
    I(0x64, OP_NOP, AM_ZERO_PAGE, 3, false),

    I(0x14, OP_NOP, AM_ZERO_PAGE_X, 4, false),
    I(0x34, OP_NOP, AM_ZERO_PAGE_X, 4, false),
    I(0x54, OP_NOP, AM_ZERO_PAGE_X, 4, false),
    I(0x74, OP_NOP, AM_ZERO_PAGE_X, 4, false),
    I(0xD4, OP_NOP, AM_ZERO_PAGE_X, 4, false),
    I(0xF4, OP_NOP, AM_ZERO_PAGE_X, 4, false),

    I(0x0C, OP_NOP, AM_ABSOLUTE, 4, false),
    I(0x1C, OP_NOP, AM_ABSOLUTE_X, 4, true),
    I(0x3C, OP_NOP, AM_ABSOLUTE_X, 4, true),
    I(0x5C, OP_NOP, AM_ABSOLUTE_X, 4, true),
    I(0x7C, OP_NOP, AM_ABSOLUTE_X, 4, true),
    I(0xDC, OP_NOP, AM_ABSOLUTE_X, 4, true),
    I(0xFC, OP_NOP, AM_ABSOLUTE_X, 4, true),

    /* KIL / JAM */
    I(0x02, OP_KIL, AM_IMPLIED, 2, false),
    I(0x12, OP_KIL, AM_IMPLIED, 2, false),
    I(0x22, OP_KIL, AM_IMPLIED, 2, false),
    I(0x32, OP_KIL, AM_IMPLIED, 2, false),
    I(0x42, OP_KIL, AM_IMPLIED, 2, false),
    I(0x52, OP_KIL, AM_IMPLIED, 2, false),
    I(0x62, OP_KIL, AM_IMPLIED, 2, false),
    I(0x72, OP_KIL, AM_IMPLIED, 2, false),
    I(0x92, OP_KIL, AM_IMPLIED, 2, false),
    I(0xB2, OP_KIL, AM_IMPLIED, 2, false),
    I(0xD2, OP_KIL, AM_IMPLIED, 2, false),
    I(0xF2, OP_KIL, AM_IMPLIED, 2, false),

    /* SLO */
    I(0x03, OP_SLO, AM_INDIRECT_X, 8, false),
    I(0x07, OP_SLO, AM_ZERO_PAGE, 5, false),
    I(0x0F, OP_SLO, AM_ABSOLUTE, 6, false),
    I(0x13, OP_SLO, AM_INDIRECT_Y, 8, false),
    I(0x17, OP_SLO, AM_ZERO_PAGE_X, 6, false),
    I(0x1B, OP_SLO, AM_ABSOLUTE_Y, 7, false),
    I(0x1F, OP_SLO, AM_ABSOLUTE_X, 7, false),

    /* RLA */
    I(0x23, OP_RLA, AM_INDIRECT_X, 8, false),
    I(0x27, OP_RLA, AM_ZERO_PAGE, 5, false),
    I(0x2F, OP_RLA, AM_ABSOLUTE, 6, false),
    I(0x33, OP_RLA, AM_INDIRECT_Y, 8, false),
    I(0x37, OP_RLA, AM_ZERO_PAGE_X, 6, false),
    I(0x3B, OP_RLA, AM_ABSOLUTE_Y, 7, false),
    I(0x3F, OP_RLA, AM_ABSOLUTE_X, 7, false),

    /* SRE */
    I(0x43, OP_SRE, AM_INDIRECT_X, 8, false),
    I(0x47, OP_SRE, AM_ZERO_PAGE, 5, false),
    I(0x4F, OP_SRE, AM_ABSOLUTE, 6, false),
    I(0x53, OP_SRE, AM_INDIRECT_Y, 8, false),
    I(0x57, OP_SRE, AM_ZERO_PAGE_X, 6, false),
    I(0x5B, OP_SRE, AM_ABSOLUTE_Y, 7, false),
    I(0x5F, OP_SRE, AM_ABSOLUTE_X, 7, false),

    /* RRA */
    I(0x63, OP_RRA, AM_INDIRECT_X, 8, false),
    I(0x67, OP_RRA, AM_ZERO_PAGE, 5, false),
    I(0x6F, OP_RRA, AM_ABSOLUTE, 6, false),
    I(0x73, OP_RRA, AM_INDIRECT_Y, 8, false),
    I(0x77, OP_RRA, AM_ZERO_PAGE_X, 6, false),
    I(0x7B, OP_RRA, AM_ABSOLUTE_Y, 7, false),
    I(0x7F, OP_RRA, AM_ABSOLUTE_X, 7, false),

    /* SAX */
    I(0x83, OP_SAX, AM_INDIRECT_X, 6, false),
    I(0x87, OP_SAX, AM_ZERO_PAGE, 3, false),
    I(0x8F, OP_SAX, AM_ABSOLUTE, 4, false),
    I(0x97, OP_SAX, AM_ZERO_PAGE_Y, 4, false),

    /* LAX */
    I(0xA3, OP_LAX, AM_INDIRECT_X, 6, false),
    I(0xA7, OP_LAX, AM_ZERO_PAGE, 3, false),
    I(0xAF, OP_LAX, AM_ABSOLUTE, 4, false),
    I(0xB3, OP_LAX, AM_INDIRECT_Y, 5, true),
    I(0xB7, OP_LAX, AM_ZERO_PAGE_Y, 4, false),
    I(0xBF, OP_LAX, AM_ABSOLUTE_Y, 4, true),

    /* DCP */
    I(0xC3, OP_DCP, AM_INDIRECT_X, 8, false),
    I(0xC7, OP_DCP, AM_ZERO_PAGE, 5, false),
    I(0xCF, OP_DCP, AM_ABSOLUTE, 6, false),
    I(0xD3, OP_DCP, AM_INDIRECT_Y, 8, false),
    I(0xD7, OP_DCP, AM_ZERO_PAGE_X, 6, false),
    I(0xDB, OP_DCP, AM_ABSOLUTE_Y, 7, false),
    I(0xDF, OP_DCP, AM_ABSOLUTE_X, 7, false),

    /* ISC */
    I(0xE3, OP_ISC, AM_INDIRECT_X, 8, false),
    I(0xE7, OP_ISC, AM_ZERO_PAGE, 5, false),
    I(0xEF, OP_ISC, AM_ABSOLUTE, 6, false),
    I(0xF3, OP_ISC, AM_INDIRECT_Y, 8, false),
    I(0xF7, OP_ISC, AM_ZERO_PAGE_X, 6, false),
    I(0xFB, OP_ISC, AM_ABSOLUTE_Y, 7, false),
    I(0xFF, OP_ISC, AM_ABSOLUTE_X, 7, false),

    /* Outras instruções não oficiais estáveis */
    I(0x0B, OP_ANC, AM_IMMEDIATE, 2, false),
    I(0x2B, OP_ANC, AM_IMMEDIATE, 2, false),
    I(0x4B, OP_ALR, AM_IMMEDIATE, 2, false),
    I(0x6B, OP_ARR, AM_IMMEDIATE, 2, false),
    I(0xCB, OP_AXS, AM_IMMEDIATE, 2, false),
    I(0xEB, OP_SBC, AM_IMMEDIATE, 2, false)
};

#undef I

/* ============================================================
   LEITURA E ENDEREÇAMENTO
   ============================================================ */

static uint8_t fetch(CPU *cpu) {
    return cpu_read(cpu, cpu->pc++);
}

static uint16_t fetch_word(CPU *cpu) {
    uint8_t low = fetch(cpu);
    uint8_t high = fetch(cpu);

    return (uint16_t)(low | ((uint16_t)high << 8));
}

static uint16_t zero_page_word(CPU *cpu, uint8_t address) {
    uint8_t low = cpu_read(cpu, address);
    uint8_t high = cpu_read(cpu, (uint8_t)(address + 1));

    return (uint16_t)(low | ((uint16_t)high << 8));
}

static uint16_t resolve_address(
    CPU *cpu,
    AddressMode mode,
    bool *crossed
) {
    uint16_t base;
    uint16_t result;

    *crossed = false;

    switch (mode) {
        case AM_IMMEDIATE:
            return cpu->pc++;

        case AM_ZERO_PAGE:
            return fetch(cpu);

        case AM_ZERO_PAGE_X:
            base = fetch(cpu);
            cpu_read(cpu, (uint8_t)base);
            return (uint8_t)(base + cpu->x);

        case AM_ZERO_PAGE_Y:
            base = fetch(cpu);
            cpu_read(cpu, (uint8_t)base);
            return (uint8_t)(base + cpu->y);

        case AM_ABSOLUTE:
            return fetch_word(cpu);

        case AM_ABSOLUTE_X:
            base = fetch_word(cpu);
            result = (uint16_t)(base + cpu->x);
            *crossed = (base & 0xFF00) != (result & 0xFF00);
            return result;

        case AM_ABSOLUTE_Y:
            base = fetch_word(cpu);
            result = (uint16_t)(base + cpu->y);
            *crossed = (base & 0xFF00) != (result & 0xFF00);
            return result;

        case AM_INDIRECT_X: {
            uint8_t pointer = fetch(cpu);
            cpu_read(cpu, pointer);
            pointer = (uint8_t)(pointer + cpu->x);
            return zero_page_word(cpu, pointer);
        }

        case AM_INDIRECT_Y: {
            uint8_t pointer = fetch(cpu);
            base = zero_page_word(cpu, pointer);
            result = (uint16_t)(base + cpu->y);
            *crossed = (base & 0xFF00) != (result & 0xFF00);
            return result;
        }

        default:
            return 0;
    }
}

static uint16_t resolve_write_address(
    CPU *cpu,
    AddressMode mode,
    bool *crossed
) {
    uint16_t address;
    uint16_t base;

    *crossed = false;

    switch (mode) {
        case AM_ZERO_PAGE_X:
        case AM_ZERO_PAGE_Y:
        case AM_INDIRECT_X:
            return resolve_address(cpu, mode, crossed);

        case AM_ABSOLUTE_X:
        case AM_ABSOLUTE_Y:
            address = resolve_address(cpu, mode, crossed);
            base = (uint16_t)(address -
                (mode == AM_ABSOLUTE_X ? cpu->x : cpu->y));

            cpu_read(
                cpu,
                (base & 0xFF00) | (address & 0x00FF)
            );

            return address;

        case AM_INDIRECT_Y:
            address = resolve_address(cpu, mode, crossed);
            base = (uint16_t)(address - cpu->y);

            cpu_read(
                cpu,
                (base & 0xFF00) | (address & 0x00FF)
            );

            return address;

        default:
            return resolve_address(cpu, mode, crossed);
    }
}

static uint8_t read_operand(
    CPU *cpu,
    AddressMode mode,
    uint16_t *address,
    bool *crossed
) {
    *address = resolve_address(cpu, mode, crossed);

    if (mode == AM_IMMEDIATE) {
        return cpu_read(cpu, *address);
    }

    if (*crossed &&
        (mode == AM_ABSOLUTE_X ||
         mode == AM_ABSOLUTE_Y ||
         mode == AM_INDIRECT_Y)) {

        uint16_t index =
            mode == AM_ABSOLUTE_X ? cpu->x : cpu->y;

        uint16_t base = (uint16_t)(*address - index);

        cpu_read(
            cpu,
            (base & 0xFF00) | (*address & 0x00FF)
        );
    }

    return cpu_read(cpu, *address);
}

/* ============================================================
   FLAGS E ARITMÉTICA
   ============================================================ */

static void update_nz(CPU *cpu, uint8_t value) {
    cpu_update_zero_negative(cpu, value);
}

static void adc(CPU *cpu, uint8_t value) {
    uint8_t old = cpu->a;

    uint16_t result =
        (uint16_t)old + value +
        (cpu_get_flag(cpu, FLAG_C) ? 1 : 0);

    uint8_t output = (uint8_t)result;

    cpu_set_flag(cpu, FLAG_C, result > 0xFF);

    cpu_set_flag(
        cpu,
        FLAG_V,
        ((~(old ^ value) & (old ^ output)) & 0x80) != 0
    );

    cpu->a = output;
    update_nz(cpu, output);
}

static void sbc(CPU *cpu, uint8_t value) {
    adc(cpu, (uint8_t)~value);
}

static void compare(CPU *cpu, uint8_t reg, uint8_t value) {
    uint8_t result = (uint8_t)(reg - value);

    cpu_set_flag(cpu, FLAG_C, reg >= value);
    update_nz(cpu, result);
}

static uint8_t asl(CPU *cpu, uint8_t value) {
    cpu_set_flag(cpu, FLAG_C, (value & 0x80) != 0);
    value <<= 1;
    update_nz(cpu, value);
    return value;
}

static uint8_t lsr(CPU *cpu, uint8_t value) {
    cpu_set_flag(cpu, FLAG_C, (value & 1) != 0);
    value >>= 1;
    update_nz(cpu, value);
    return value;
}

static uint8_t rol(CPU *cpu, uint8_t value) {
    bool carry = cpu_get_flag(cpu, FLAG_C);
    bool new_carry = (value & 0x80) != 0;

    value = (uint8_t)((value << 1) | (carry ? 1 : 0));

    cpu_set_flag(cpu, FLAG_C, new_carry);
    update_nz(cpu, value);

    return value;
}

static uint8_t ror(CPU *cpu, uint8_t value) {
    bool carry = cpu_get_flag(cpu, FLAG_C);
    bool new_carry = (value & 1) != 0;

    value = (uint8_t)(
        (value >> 1) | (carry ? 0x80 : 0)
    );

    cpu_set_flag(cpu, FLAG_C, new_carry);
    update_nz(cpu, value);

    return value;
}

/* ============================================================
   BRANCHES
   ============================================================ */

static bool branch_condition(CPU *cpu, uint8_t opcode) {
    switch (opcode) {
        case 0x10: return !cpu_get_flag(cpu, FLAG_N);
        case 0x30: return cpu_get_flag(cpu, FLAG_N);
        case 0x50: return !cpu_get_flag(cpu, FLAG_V);
        case 0x70: return cpu_get_flag(cpu, FLAG_V);
        case 0x90: return !cpu_get_flag(cpu, FLAG_C);
        case 0xB0: return cpu_get_flag(cpu, FLAG_C);
        case 0xD0: return !cpu_get_flag(cpu, FLAG_Z);
        case 0xF0: return cpu_get_flag(cpu, FLAG_Z);
        default: return false;
    }
}

static uint8_t execute_branch(CPU *cpu, uint8_t opcode) {
    int8_t offset = (int8_t)fetch(cpu);

    if (!branch_condition(cpu, opcode)) {
        return 0;
    }

    uint16_t old_pc = cpu->pc;
    uint16_t target = (uint16_t)(old_pc + offset);

    cpu_read(cpu, old_pc);

    if ((old_pc & 0xFF00) != (target & 0xFF00)) {
        cpu_read(
            cpu,
            (old_pc & 0xFF00) | (target & 0x00FF)
        );

        cpu->pc = target;
        return 2;
    }

    cpu->pc = target;
    return 1;
}

/* ============================================================
   OPERAÇÕES DE MEMÓRIA
   ============================================================ */

static void execute_rmw(
    CPU *cpu,
    Operation operation,
    uint16_t address
) {
    uint8_t value = cpu_read(cpu, address);

    /* Escrita fictícia do valor antigo. */
    cpu_write(cpu, address, value);

    switch (operation) {
        case OP_ASL:
            value = asl(cpu, value);
            break;

        case OP_LSR:
            value = lsr(cpu, value);
            break;

        case OP_ROL:
            value = rol(cpu, value);
            break;

        case OP_ROR:
            value = ror(cpu, value);
            break;

        case OP_DEC:
            value--;
            update_nz(cpu, value);
            break;

        case OP_INC:
            value++;
            update_nz(cpu, value);
            break;

        case OP_SLO:
            value = asl(cpu, value);
            cpu->a |= value;
            update_nz(cpu, cpu->a);
            break;

        case OP_RLA:
            value = rol(cpu, value);
            cpu->a &= value;
            update_nz(cpu, cpu->a);
            break;

        case OP_SRE:
            value = lsr(cpu, value);
            cpu->a ^= value;
            update_nz(cpu, cpu->a);
            break;

        case OP_RRA:
            value = ror(cpu, value);
            adc(cpu, value);
            break;

        case OP_DCP:
            value--;
            compare(cpu, cpu->a, value);
            break;

        case OP_ISC:
            value++;
            sbc(cpu, value);
            break;

        default:
            break;
    }

    cpu_write(cpu, address, value);
}

/* ============================================================
   EXECUÇÃO
   ============================================================ */

void cpu_step(CPU *cpu) {
    if (cpu == NULL || cpu->jammed) {
        return;
    }

    if (cpu_handle_interrupt(cpu)) {
        return;
    }

    uint16_t instruction_address = cpu->pc;
    uint8_t opcode = fetch(cpu);

    Instruction instruction = instructions[opcode];

    /* Entradas não classificadas possuem zero ciclos na tabela. */
    if (instruction.cycles == 0) {
        cpu_read(cpu, cpu->pc);
        cpu->cycles += 2;

        fprintf(
            stderr,
            "[CPU] Opcode nao classificado: $%02X em $%04X\n",
            opcode,
            instruction_address
        );

        return;
    }

    AddressMode mode = instruction.mode;
    Operation operation = instruction.operation;

    uint16_t address = 0;
    uint8_t value = 0;
    bool crossed = false;
    uint8_t extra_cycles = 0;

    switch (operation) {

        case OP_KIL:
            cpu->jammed = true;
            cpu->cycles += instruction.cycles;
            break;

        case OP_NOP:
            if (mode != AM_IMPLIED) {
                value = read_operand(
                    cpu, mode, &address, &crossed
                );
                (void)value;
            } else {
                cpu_read(cpu, cpu->pc);
            }

            cpu->cycles += instruction.cycles;

            if (crossed && instruction.page_penalty) {
                cpu->cycles++;
            }
            break;

        case OP_BRK:
            cpu_read(cpu, cpu->pc);
            cpu->pc++;

            cpu_push(cpu, (uint8_t)(cpu->pc >> 8));
            cpu_push(cpu, (uint8_t)cpu->pc);
            cpu_push(cpu, cpu->status | FLAG_B | FLAG_U);

            cpu_set_flag(cpu, FLAG_I, true);

            value = cpu_read(cpu, 0xFFFE);
            address = cpu_read(cpu, 0xFFFF);

            cpu->pc = (uint16_t)(value | (address << 8));

            cpu->cycles += 7;
            break;

        case OP_ORA:
        case OP_AND:
        case OP_EOR:
        case OP_ADC:
        case OP_SBC:
        case OP_LDA:
        case OP_LDX:
        case OP_LDY:
        case OP_CMP:
        case OP_CPX:
        case OP_CPY:
        case OP_BIT:
        case OP_LAX:
        case OP_ANC:
        case OP_ALR:
        case OP_ARR:
        case OP_AXS: {
            value = read_operand(
                cpu, mode, &address, &crossed
            );

            switch (operation) {
                case OP_ORA:
                    cpu->a |= value;
                    update_nz(cpu, cpu->a);
                    break;

                case OP_AND:
                    cpu->a &= value;
                    update_nz(cpu, cpu->a);
                    break;

                case OP_EOR:
                    cpu->a ^= value;
                    update_nz(cpu, cpu->a);
                    break;

                case OP_ADC:
                    adc(cpu, value);
                    break;

                case OP_SBC:
                    sbc(cpu, value);
                    break;

                case OP_LDA:
                    cpu->a = value;
                    update_nz(cpu, value);
                    break;

                case OP_LDX:
                    cpu->x = value;
                    update_nz(cpu, value);
                    break;

                case OP_LDY:
                    cpu->y = value;
                    update_nz(cpu, value);
                    break;

                case OP_CMP:
                    compare(cpu, cpu->a, value);
                    break;

                case OP_CPX:
                    compare(cpu, cpu->x, value);
                    break;

                case OP_CPY:
                    compare(cpu, cpu->y, value);
                    break;

                case OP_BIT:
                    cpu_set_flag(cpu, FLAG_Z, (cpu->a & value) == 0);
                    cpu_set_flag(cpu, FLAG_N, (value & 0x80) != 0);
                    cpu_set_flag(cpu, FLAG_V, (value & 0x40) != 0);
                    break;

                case OP_LAX:
                    cpu->a = value;
                    cpu->x = value;
                    update_nz(cpu, value);
                    break;

                case OP_ANC:
                    cpu->a &= value;
                    update_nz(cpu, cpu->a);
                    cpu_set_flag(cpu, FLAG_C, (cpu->a & 0x80) != 0);
                    break;

                case OP_ALR:
                    cpu->a &= value;
                    cpu->a = lsr(cpu, cpu->a);
                    break;

                case OP_ARR:
                    cpu->a &= value;
                    cpu->a = ror(cpu, cpu->a);
                    cpu_set_flag(cpu, FLAG_C, (cpu->a & 0x40) != 0);
                    cpu_set_flag(
                        cpu,
                        FLAG_V,
                        ((cpu->a >> 6) ^ (cpu->a >> 5)) & 1
                    );
                    break;

                case OP_AXS: {
                    uint8_t combined = cpu->a & cpu->x;
                    cpu_set_flag(cpu, FLAG_C, combined >= value);
                    cpu->x = (uint8_t)(combined - value);
                    update_nz(cpu, cpu->x);
                    break;
                }

                default:
                    break;
            }

            cpu->cycles += instruction.cycles;

            if (crossed && instruction.page_penalty) {
                cpu->cycles++;
            }
            break;
        }

        case OP_STA:
        case OP_STX:
        case OP_STY:
        case OP_SAX: {
            address = resolve_write_address(
                cpu, mode, &crossed
            );

            if (operation == OP_STA) {
                value = cpu->a;
            } else if (operation == OP_STX) {
                value = cpu->x;
            } else if (operation == OP_STY) {
                value = cpu->y;
            } else {
                value = cpu->a & cpu->x;
            }

            cpu_write(cpu, address, value);
            cpu->cycles += instruction.cycles;
            break;
        }

        case OP_ASL:
        case OP_LSR:
        case OP_ROL:
        case OP_ROR:
            if (mode == AM_ACCUMULATOR) {
                cpu_read(cpu, cpu->pc);

                if (operation == OP_ASL) cpu->a = asl(cpu, cpu->a);
                if (operation == OP_LSR) cpu->a = lsr(cpu, cpu->a);
                if (operation == OP_ROL) cpu->a = rol(cpu, cpu->a);
                if (operation == OP_ROR) cpu->a = ror(cpu, cpu->a);
            } else {
                address = resolve_write_address(
                    cpu, mode, &crossed
                );
                execute_rmw(cpu, operation, address);
            }

            cpu->cycles += instruction.cycles;
            break;

        case OP_DEC:
        case OP_INC:
        case OP_SLO:
        case OP_RLA:
        case OP_SRE:
        case OP_RRA:
        case OP_DCP:
        case OP_ISC:
            address = resolve_write_address(
                cpu, mode, &crossed
            );

            execute_rmw(cpu, operation, address);

            cpu->cycles += instruction.cycles;
            break;

        case OP_JMP:
            if (mode == AM_ABSOLUTE) {
                cpu->pc = fetch_word(cpu);
            } else {
                uint16_t pointer = fetch_word(cpu);

                uint8_t low = cpu_read(cpu, pointer);

                /*
                 * Comportamento original do 6502:
                 * o byte alto não atravessa a página.
                 */
                uint16_t high_address =
                    (pointer & 0xFF00) |
                    ((pointer + 1) & 0x00FF);

                uint8_t high = cpu_read(cpu, high_address);

                cpu->pc = (uint16_t)(
                    low | ((uint16_t)high << 8)
                );
            }

            cpu->cycles += instruction.cycles;
            break;

        case OP_JSR: {
            uint8_t low = fetch(cpu);

            cpu_read(cpu, CPU_STACK_START + cpu->sp);

            uint16_t return_address = cpu->pc;

            cpu_push(cpu, (uint8_t)(return_address >> 8));
            cpu_push(cpu, (uint8_t)return_address);

            uint8_t high = fetch(cpu);

            cpu->pc = (uint16_t)(
                low | ((uint16_t)high << 8)
            );

            cpu->cycles += instruction.cycles;
            break;
        }

        case OP_RTS:
            cpu_read(cpu, cpu->pc);
            cpu_read(cpu, CPU_STACK_START + cpu->sp);

            value = cpu_pop(cpu);
            address = cpu_pop(cpu);

            cpu->pc = (uint16_t)(
                value | (address << 8)
            );

            cpu_read(cpu, cpu->pc);
            cpu->pc++;

            cpu->cycles += instruction.cycles;
            break;

        case OP_RTI:
            cpu_read(cpu, cpu->pc);
            cpu_read(cpu, CPU_STACK_START + cpu->sp);

            cpu->status = cpu_pop(cpu);
            cpu->status &= (uint8_t)~FLAG_B;
            cpu->status |= FLAG_U;

            value = cpu_pop(cpu);
            address = cpu_pop(cpu);

            cpu->pc = (uint16_t)(
                value | (address << 8)
            );

            cpu->cycles += instruction.cycles;
            break;

        case OP_BRANCH:
            extra_cycles = execute_branch(cpu, opcode);
            cpu->cycles += instruction.cycles + extra_cycles;
            break;

        case OP_PHA:
            cpu_read(cpu, cpu->pc);
            cpu_push(cpu, cpu->a);
            cpu->cycles += instruction.cycles;
            break;

        case OP_PHP:
            cpu_read(cpu, cpu->pc);
            cpu_push(cpu, cpu->status | FLAG_B | FLAG_U);
            cpu->cycles += instruction.cycles;
            break;

        case OP_PLA:
            cpu_read(cpu, cpu->pc);
            cpu_read(cpu, CPU_STACK_START + cpu->sp);
            cpu->a = cpu_pop(cpu);
            update_nz(cpu, cpu->a);
            cpu->cycles += instruction.cycles;
            break;

        case OP_PLP:
            cpu_read(cpu, cpu->pc);
            cpu_read(cpu, CPU_STACK_START + cpu->sp);

            cpu->status = cpu_pop(cpu);
            cpu->status &= (uint8_t)~FLAG_B;
            cpu->status |= FLAG_U;

            cpu->cycles += instruction.cycles;
            break;

        case OP_CLC:
            cpu_set_flag(cpu, FLAG_C, false);
            goto implied;

        case OP_SEC:
            cpu_set_flag(cpu, FLAG_C, true);
            goto implied;

        case OP_CLI:
            cpu_set_flag(cpu, FLAG_I, false);
            goto implied;

        case OP_SEI:
            cpu_set_flag(cpu, FLAG_I, true);
            goto implied;

        case OP_CLV:
            cpu_set_flag(cpu, FLAG_V, false);
            goto implied;

        case OP_CLD:
            cpu_set_flag(cpu, FLAG_D, false);
            goto implied;

        case OP_SED:
            cpu_set_flag(cpu, FLAG_D, true);
            goto implied;

        case OP_TAX:
            cpu->x = cpu->a;
            update_nz(cpu, cpu->x);
            goto implied;

        case OP_TAY:
            cpu->y = cpu->a;
            update_nz(cpu, cpu->y);
            goto implied;

        case OP_TXA:
            cpu->a = cpu->x;
            update_nz(cpu, cpu->a);
            goto implied;

        case OP_TYA:
            cpu->a = cpu->y;
            update_nz(cpu, cpu->a);
            goto implied;

        case OP_TSX:
            cpu->x = cpu->sp;
            update_nz(cpu, cpu->x);
            goto implied;

        case OP_TXS:
            cpu->sp = cpu->x;
            goto implied;

        case OP_DEX:
            cpu->x--;
            update_nz(cpu, cpu->x);
            goto implied;

        case OP_DEY:
            cpu->y--;
            update_nz(cpu, cpu->y);
            goto implied;

        case OP_INX:
            cpu->x++;
            update_nz(cpu, cpu->x);
            goto implied;

        case OP_INY:
            cpu->y++;
            update_nz(cpu, cpu->y);

        implied:
            cpu_read(cpu, cpu->pc);
            cpu->cycles += instruction.cycles;
            break;

        default:
            /*
             * Opcode não classificado:
             * não é automaticamente um JAM.
             *
             * O comportamento é tratado como NOP de dois ciclos.
             */
            cpu_read(cpu, cpu->pc);
            cpu->cycles += 2;

            fprintf(
                stderr,
                "[CPU] Opcode nao classificado: $%02X em $%04X\n",
                opcode,
                instruction_address
            );
            break;
    }
}
