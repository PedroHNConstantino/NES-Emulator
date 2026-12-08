
#include <assert.h>
#include <stdio.h>

#include "cpu.h"

/* Teste dos registradores */
static void test_registers(void) {
    CPU cpu;
    cpu_init(&cpu);

    assert(cpu.a == 0);
    assert(cpu.x == 0);
    assert(cpu.y == 0);
    assert(cpu.sp == 0xFD);

    printf("[OK] Registradores\n");
}

/* Teste das flags */
static void test_flags(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu_update_zero_negative(&cpu, 0);
    assert(cpu_get_flag(&cpu, FLAG_Z));

    cpu_update_zero_negative(&cpu, 0x80);
    assert(cpu_get_flag(&cpu, FLAG_N));

    printf("[OK] Flags\n");
}

/* Teste da pilha */
static void test_stack(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu_push(&cpu, 0x42);

    assert(cpu_pop(&cpu) == 0x42);

    printf("[OK] Pilha\n");
}

/* Teste LDA imediato */
static void test_lda(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.memory[0x8000] = 0xA9; // LDA imediato
    cpu.memory[0x8001] = 0x42;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x42);
    assert(cpu.pc == 0x8002);
    assert(cpu.cycles == 2);

    printf("[OK] LDA imediato\n");
}

/* Teste ADC */
static void test_adc(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 10;

    cpu.memory[0x8000] = 0x69;
    cpu.memory[0x8001] = 20;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 30);

    printf("[OK] ADC imediato\n");
}

/* Teste LDA Zero Page */
static void test_lda_zero_page(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.memory[0x8000] = 0xA5;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0x75;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x75);
    assert(cpu.cycles == 3);

    printf("[OK] LDA Zero Page\n");
}

/* Teste LDA Absolute,X */
static void test_lda_absolute_x(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.x = 1;

    cpu.memory[0x8000] = 0xBD;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;

    cpu.memory[0x2001] = 0x55;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x55);
    assert(cpu.cycles == 4);

    printf("[OK] LDA Absolute,X\n");
}

/* Teste cruzamento de página */
static void test_page_crossing(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.x = 1;

    cpu.memory[0x8000] = 0xBD;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;

    cpu.memory[0x2100] = 0x42;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x42);
    assert(cpu.cycles == 5);

    printf("[OK] Cruzamento de página\n");
}


static void test_asl(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0x81;
    cpu.memory[0x8000] = 0x0A;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x02);
    assert(cpu_get_flag(&cpu, FLAG_C));
    assert(cpu.cycles == 2);

    printf("[OK] ASL\n");
}

static void test_rol(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0x80;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0x2A;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x01);
    assert(cpu_get_flag(&cpu, FLAG_C));

    printf("[OK] ROL\n");
}

static void test_inc(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.memory[0x8000] = 0xE6;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0xFF;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x0040] == 0x00);
    assert(cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu.cycles == 5);

    printf("[OK] INC\n");
}

static void test_dec(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.memory[0x8000] = 0xCE;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2000] = 0x00;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x2000] == 0xFF);
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(cpu.cycles == 6);

    printf("[OK] DEC\n");
}

static void test_jsr_rts(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.memory[0x8000] = 0x20;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x90;

    cpu.memory[0x9000] = 0x60;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.pc == 0x9000);

    cpu_step(&cpu);

    assert(cpu.pc == 0x8003);
    assert(cpu.sp == 0xFD);
    assert(cpu.cycles == 12);

    printf("[OK] JSR e RTS\n");
}


static void test_lsr(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0x03;
    cpu.memory[0x8000] = 0x4A;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x01);
    assert(cpu_get_flag(&cpu, FLAG_C));
    assert(cpu.cycles == 2);

    printf("[OK] LSR\n");
}

static void test_ror(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0x01;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0x6A;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x80);
    assert(cpu_get_flag(&cpu, FLAG_C));
    assert(cpu_get_flag(&cpu, FLAG_N));

    printf("[OK] ROR\n");
}


static void test_bit(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0x0F;

    cpu.memory[0x8000] = 0x24;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0xC0;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(cpu_get_flag(&cpu, FLAG_V));
    assert(cpu.cycles == 3);

    printf("[OK] BIT\n");
}


static void test_brk(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.pc = 0x8000;

    cpu.memory[0x8000] = 0x00;
    cpu.memory[0x8001] = 0xEA;

    /* Vetor BRK/IRQ aponta para 0x9000 */
    cpu.memory[0xFFFE] = 0x00;
    cpu.memory[0xFFFF] = 0x90;

    cpu_step(&cpu);

    assert(cpu.pc == 0x9000);
    assert(cpu.sp == 0xFA);
    assert(cpu_get_flag(&cpu, FLAG_I));

    /* O endereço salvo deve ser 0x8002 */
    assert(cpu.memory[0x01FD] == 0x80);
    assert(cpu.memory[0x01FC] == 0x02);

    /* A cópia do status na pilha deve ter B ativado */
    assert(cpu_get_flag(
        &(CPU){ .status = cpu.memory[0x01FB] },
        FLAG_B
    ));

    assert(cpu.cycles == 7);

    printf("[OK] BRK\n");
}

static void test_rti(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.pc = 0x9000;
    cpu.sp = 0xFA;

    /* Simula os dados deixados na pilha por uma interrupção */
    cpu.memory[0x01FB] = FLAG_U | FLAG_C | FLAG_B;
    cpu.memory[0x01FC] = 0x34;
    cpu.memory[0x01FD] = 0x80;

    cpu.memory[0x9000] = 0x40;

    cpu_step(&cpu);

    assert(cpu.pc == 0x8034);
    assert(cpu.sp == 0xFD);
    assert(cpu_get_flag(&cpu, FLAG_C));
    assert(!cpu_get_flag(&cpu, FLAG_B));
    assert(cpu_get_flag(&cpu, FLAG_U));
    assert(cpu.cycles == 6);

    printf("[OK] RTI\n");
}


static void test_nmi(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.pc = 0x8000;

    cpu.memory[0xFFFA] = 0x00;
    cpu.memory[0xFFFB] = 0x90;

    cpu_request_nmi(&cpu);

    cpu_step(&cpu);

    assert(cpu.pc == 0x9000);
    assert(cpu.sp == 0xFA);
    assert(cpu.cycles == 7);
    assert(!cpu.nmi_pending);
    assert(cpu_get_flag(&cpu, FLAG_I));

    /* Verifica o endereço salvo */
    assert(cpu.memory[0x01FD] == 0x80);
    assert(cpu.memory[0x01FC] == 0x00);

    /* Interrupção externa não salva B ativada */
    assert((cpu.memory[0x01FB] & FLAG_B) == 0);

    printf("[OK] NMI\n");
}
    
static void test_irq(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.pc = 0x8000;
    cpu.memory[0x8000] = 0xEA; // NOP

    cpu.memory[0xFFFE] = 0x00;
    cpu.memory[0xFFFF] = 0xA0;

    cpu_request_irq(&cpu);

    /* IRQ bloqueada porque FLAG_I está ativada */
    cpu_step(&cpu);

    assert(cpu.pc == 0x8001);
    assert(cpu.irq_pending);
    assert(cpu.cycles == 2);

    /* Libera as interrupções */
    cpu_set_flag(&cpu, FLAG_I, false);

    cpu_step(&cpu);

    assert(cpu.pc == 0xA000);
    assert(cpu.sp == 0xFA);
    assert(cpu.cycles == 9);
    assert(!cpu.irq_pending);
    assert(cpu_get_flag(&cpu, FLAG_I));

    printf("[OK] IRQ\n");
}

static void test_nmi_priority(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.pc = 0x8000;
    cpu_set_flag(&cpu, FLAG_I, false);

    cpu.memory[0xFFFA] = 0x00;
    cpu.memory[0xFFFB] = 0x90;

    cpu.memory[0xFFFE] = 0x00;
    cpu.memory[0xFFFF] = 0xA0;

    cpu_request_irq(&cpu);
    cpu_request_nmi(&cpu);

    cpu_step(&cpu);

    assert(cpu.pc == 0x9000);
    assert(!cpu.nmi_pending);
    assert(cpu.irq_pending);

    printf("[OK] Prioridade NMI sobre IRQ\n");
}

static void test_transfer_instructions(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0x80;
    cpu.sp = 0x00;

    cpu.memory[0x8000] = 0xAA; // TAX
    cpu.memory[0x8001] = 0xA8; // TAY
    cpu.memory[0x8002] = 0x8A; // TXA
    cpu.memory[0x8003] = 0x98; // TYA
    cpu.memory[0x8004] = 0xBA; // TSX
    cpu.memory[0x8005] = 0x9A; // TXS

    cpu.pc = 0x8000;

    /* TAX */
    cpu_step(&cpu);
    assert(cpu.x == 0x80);
    assert(cpu_get_flag(&cpu, FLAG_N));

    /* TAY */
    cpu_step(&cpu);
    assert(cpu.y == 0x80);

    /* TXA */
    cpu_step(&cpu);
    assert(cpu.a == 0x80);

    /* TYA */
    cpu_step(&cpu);
    assert(cpu.a == 0x80);

    /* TSX */
    cpu_step(&cpu);
    assert(cpu.x == 0x00);
    assert(cpu_get_flag(&cpu, FLAG_Z));
    assert(!cpu_get_flag(&cpu, FLAG_N));

    /* TXS: não deve modificar as flags */
    cpu.x = 0x80;
    cpu_step(&cpu);
    assert(cpu.sp == 0x80);
    assert(cpu_get_flag(&cpu, FLAG_Z));
    assert(!cpu_get_flag(&cpu, FLAG_N));

    assert(cpu.cycles == 12);
    assert(cpu.pc == 0x8006);

    printf("[OK] Transferência de registradores\n");
}

static void test_increment_decrement(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.x = 0x00;
    cpu.y = 0xFF;

    cpu.memory[0x8000] = 0xE8; // INX
    cpu.memory[0x8001] = 0xC8; // INY
    cpu.memory[0x8002] = 0xCA; // DEX
    cpu.memory[0x8003] = 0x88; // DEY

    cpu.pc = 0x8000;

    /* INX: 0 -> 1 */
    cpu_step(&cpu);
    assert(cpu.x == 0x01);
    assert(!cpu_get_flag(&cpu, FLAG_Z));

    /* INY: FF -> 00 */
    cpu_step(&cpu);
    assert(cpu.y == 0x00);
    assert(cpu_get_flag(&cpu, FLAG_Z));

    /* DEX: 1 -> 0 */
    cpu_step(&cpu);
    assert(cpu.x == 0x00);
    assert(cpu_get_flag(&cpu, FLAG_Z));

    /* DEY: 0 -> FF */
    cpu_step(&cpu);
    assert(cpu.y == 0xFF);
    assert(cpu_get_flag(&cpu, FLAG_N));

    assert(cpu.cycles == 8);
    assert(cpu.pc == 0x8004);

    printf("[OK] Incremento e decremento\n");
}

static void test_flag_instructions(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.status = FLAG_U | FLAG_C | FLAG_I | FLAG_V | FLAG_D;

    cpu.memory[0x8000] = 0x18; // CLC
    cpu.memory[0x8001] = 0x38; // SEC
    cpu.memory[0x8002] = 0x58; // CLI
    cpu.memory[0x8003] = 0x78; // SEI
    cpu.memory[0x8004] = 0xB8; // CLV
    cpu.memory[0x8005] = 0xD8; // CLD
    cpu.memory[0x8006] = 0xF8; // SED

    cpu.pc = 0x8000;

    cpu_step(&cpu);
    assert(!cpu_get_flag(&cpu, FLAG_C));

    cpu_step(&cpu);
    assert(cpu_get_flag(&cpu, FLAG_C));

    cpu_step(&cpu);
    assert(!cpu_get_flag(&cpu, FLAG_I));

    cpu_step(&cpu);
    assert(cpu_get_flag(&cpu, FLAG_I));

    cpu_step(&cpu);
    assert(!cpu_get_flag(&cpu, FLAG_V));

    cpu_step(&cpu);
    assert(!cpu_get_flag(&cpu, FLAG_D));

    cpu_step(&cpu);
    assert(cpu_get_flag(&cpu, FLAG_D));

    assert(cpu.cycles == 14);
    assert(cpu.pc == 0x8007);
    assert(cpu_get_flag(&cpu, FLAG_U));

    printf("[OK] Instruções de controle das flags\n");
}

static void test_compare_instructions(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0x50;
    cpu.x = 0x30;
    cpu.y = 0x80;

    cpu.memory[0x8000] = 0xC9; // CMP #$50
    cpu.memory[0x8001] = 0x50;

    cpu.memory[0x8002] = 0xE0; // CPX #$40
    cpu.memory[0x8003] = 0x40;

    cpu.memory[0x8004] = 0xC0; // CPY #$80
    cpu.memory[0x8005] = 0x80;

    cpu.pc = 0x8000;

    /* CMP: valores iguais */
    cpu_step(&cpu);
    assert(cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu_get_flag(&cpu, FLAG_C));
    assert(cpu.a == 0x50);

    /* CPX: X menor que o valor */
    cpu_step(&cpu);
    assert(!cpu_get_flag(&cpu, FLAG_C));
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(cpu.x == 0x30);

    /* CPY: valores iguais */
    cpu_step(&cpu);
    assert(cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu_get_flag(&cpu, FLAG_C));
    assert(cpu.y == 0x80);

    assert(cpu.cycles == 6);
    assert(cpu.pc == 0x8006);

    printf("[OK] CMP, CPX e CPY\n");
}


/* Testa os modos adicionais de CMP, CPX e CPY */
static void run_compare_addressing_case(uint8_t opcode) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0x50;
    cpu.x = 2;
    cpu.y = 2;

    uint8_t original_register;
    uint16_t target = 0;
    uint8_t expected_cycles = 0;
    bool uses_a = false;
    bool uses_x = false;
    bool uses_y = false;

    cpu.memory[0x8000] = opcode;

    switch (opcode) {
        /* CMP Zero Page */
        case 0xC5:
            cpu.memory[0x8001] = 0x40;
            target = 0x0040;
            expected_cycles = 3;
            uses_a = true;
            break;

        /* CMP Zero Page,X */
        case 0xD5:
            cpu.memory[0x8001] = 0x40;
            target = 0x0042;
            expected_cycles = 4;
            uses_a = true;
            break;

        /* CMP Absolute */
        case 0xCD:
            cpu.memory[0x8001] = 0x00;
            cpu.memory[0x8002] = 0x20;
            target = 0x2000;
            expected_cycles = 4;
            uses_a = true;
            break;

        /* CMP Absolute,X */
        case 0xDD:
            cpu.memory[0x8001] = 0x00;
            cpu.memory[0x8002] = 0x20;
            target = 0x2002;
            expected_cycles = 4;
            uses_a = true;
            break;

        /* CMP Absolute,Y */
        case 0xD9:
            cpu.memory[0x8001] = 0x00;
            cpu.memory[0x8002] = 0x20;
            target = 0x2002;
            expected_cycles = 4;
            uses_a = true;
            break;

        /* CMP Indirect,X */
        case 0xC1:
            cpu.memory[0x8001] = 0x40;
            cpu.memory[0x0042] = 0x00;
            cpu.memory[0x0043] = 0x20;
            target = 0x2000;
            expected_cycles = 6;
            uses_a = true;
            break;

        /* CMP Indirect,Y */
        case 0xD1:
            cpu.memory[0x8001] = 0x40;
            cpu.memory[0x0040] = 0x00;
            cpu.memory[0x0041] = 0x20;
            target = 0x2002;
            expected_cycles = 5;
            uses_a = true;
            break;

        /* CPX Zero Page */
        case 0xE4:
            cpu.x = 0x50;
            cpu.memory[0x8001] = 0x40;
            target = 0x0040;
            expected_cycles = 3;
            uses_x = true;
            break;

        /* CPX Absolute */
        case 0xEC:
            cpu.x = 0x50;
            cpu.memory[0x8001] = 0x00;
            cpu.memory[0x8002] = 0x20;
            target = 0x2000;
            expected_cycles = 4;
            uses_x = true;
            break;

        /* CPY Zero Page */
        case 0xC4:
            cpu.y = 0x50;
            cpu.memory[0x8001] = 0x40;
            target = 0x0040;
            expected_cycles = 3;
            uses_y = true;
            break;

        /* CPY Absolute */
        case 0xCC:
            cpu.y = 0x50;
            cpu.memory[0x8001] = 0x00;
            cpu.memory[0x8002] = 0x20;
            target = 0x2000;
            expected_cycles = 4;
            uses_y = true;
            break;

        default:
            assert(0 && "Opcode de comparação desconhecido");
            return;
    }

    cpu.memory[target] = 0x60;

    original_register = uses_a ? cpu.a :
                        uses_x ? cpu.x : cpu.y;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    /* 0x50 - 0x60 = 0xF0 */
    assert(!cpu_get_flag(&cpu, FLAG_C));
    assert(!cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu_get_flag(&cpu, FLAG_N));

    /* Comparações não podem modificar registradores */
    assert((uses_a ? cpu.a :
            uses_x ? cpu.x : cpu.y) == original_register);

    assert(cpu.cycles == expected_cycles);

    if (opcode == 0xCD || opcode == 0xDD ||
        opcode == 0xD9 || opcode == 0xEC ||
        opcode == 0xCC) {
        assert(cpu.pc == 0x8003);
    } else {
        assert(cpu.pc == 0x8002);
    }
}

static void test_compare_addressing_modes(void) {
    run_compare_addressing_case(0xC5);
    run_compare_addressing_case(0xD5);
    run_compare_addressing_case(0xCD);
    run_compare_addressing_case(0xDD);
    run_compare_addressing_case(0xD9);
    run_compare_addressing_case(0xC1);
    run_compare_addressing_case(0xD1);

    run_compare_addressing_case(0xE4);
    run_compare_addressing_case(0xEC);

    run_compare_addressing_case(0xC4);
    run_compare_addressing_case(0xCC);

    printf("[OK] CMP, CPX e CPY - modos adicionais\n");
}


static void test_compare_page_crossing(void) {
    CPU cpu;

    /* CMP Absolute,X */
    cpu_init(&cpu);
    cpu.a = 0x50;
    cpu.x = 2;
    cpu.pc = 0x8000;

    cpu.memory[0x8000] = 0xDD;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2101] = 0x60;

    cpu_step(&cpu);

    assert(cpu.cycles == 5);
    assert(cpu.pc == 0x8003);
    assert(!cpu_get_flag(&cpu, FLAG_C));
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(!cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu.a == 0x50);

    /* CMP Absolute,Y */
    cpu_init(&cpu);
    cpu.a = 0x50;
    cpu.y = 2;
    cpu.pc = 0x8000;

    cpu.memory[0x8000] = 0xD9;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2101] = 0x60;

    cpu_step(&cpu);

    assert(cpu.cycles == 5);
    assert(cpu.pc == 0x8003);
    assert(!cpu_get_flag(&cpu, FLAG_C));
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(!cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu.a == 0x50);

    /* CMP Indirect,Y */
    cpu_init(&cpu);
    cpu.a = 0x50;
    cpu.y = 2;
    cpu.pc = 0x8000;

    cpu.memory[0x8000] = 0xD1;
    cpu.memory[0x8001] = 0x40;

    cpu.memory[0x0040] = 0xFF;
    cpu.memory[0x0041] = 0x20;

    cpu.memory[0x2101] = 0x60;

    cpu_step(&cpu);

    assert(cpu.cycles == 6);
    assert(cpu.pc == 0x8002);
    assert(!cpu_get_flag(&cpu, FLAG_C));
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(!cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu.a == 0x50);

    printf("[OK] CMP cruzamento de página\n");
}


static void test_logic_instructions(void) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0xF0;

    cpu.memory[0x8000] = 0x29; // AND #$0F
    cpu.memory[0x8001] = 0x0F;

    cpu.memory[0x8002] = 0x09; // ORA #$80
    cpu.memory[0x8003] = 0x80;

    cpu.memory[0x8004] = 0x49; // EOR #$FF
    cpu.memory[0x8005] = 0xFF;

    cpu.pc = 0x8000;

    /* AND: F0 & 0F = 00 */
    cpu_step(&cpu);
    assert(cpu.a == 0x00);
    assert(cpu_get_flag(&cpu, FLAG_Z));

    /* ORA: 00 | 80 = 80 */
    cpu_step(&cpu);
    assert(cpu.a == 0x80);
    assert(cpu_get_flag(&cpu, FLAG_N));

    /* EOR: 80 ^ FF = 7F */
    cpu_step(&cpu);
    assert(cpu.a == 0x7F);
    assert(!cpu_get_flag(&cpu, FLAG_N));
    assert(!cpu_get_flag(&cpu, FLAG_Z));

    assert(cpu.cycles == 6);
    assert(cpu.pc == 0x8006);

    printf("[OK] AND, ORA e EOR\n");
}


/* Testa os novos modos de endereçamento de AND, ORA e EOR */
static void run_logic_addressing_case(uint8_t opcode) {
    CPU cpu;
    cpu_init(&cpu);

    cpu.a = 0xF0;
    cpu.x = 2;
    cpu.y = 2;

    cpu.memory[0x8000] = opcode;

    uint16_t target;
    uint8_t expected_cycles;

    switch (opcode) {
        /* Zero Page,X */
        case 0x35:
        case 0x15:
        case 0x55:
            cpu.memory[0x8001] = 0x40;
            target = 0x0042;
            expected_cycles = 4;
            break;

        /* Absolute,X */
        case 0x3D:
        case 0x1D:
        case 0x5D:
            cpu.memory[0x8001] = 0x00;
            cpu.memory[0x8002] = 0x20;
            target = 0x2002;
            expected_cycles = 4;
            break;

        /* Absolute,Y */
        case 0x39:
        case 0x19:
        case 0x59:
            cpu.memory[0x8001] = 0x00;
            cpu.memory[0x8002] = 0x20;
            target = 0x2002;
            expected_cycles = 4;
            break;

        /* Indirect,X */
        case 0x21:
        case 0x01:
        case 0x41:
            cpu.memory[0x8001] = 0x40;
            cpu.memory[0x0042] = 0x00;
            cpu.memory[0x0043] = 0x20;
            target = 0x2000;
            expected_cycles = 6;
            break;

        /* Indirect,Y */
        case 0x31:
        case 0x11:
        case 0x51:
            cpu.memory[0x8001] = 0x40;
            cpu.memory[0x0040] = 0x00;
            cpu.memory[0x0041] = 0x20;
            target = 0x2002;
            expected_cycles = 5;
            break;

        default:
            assert(0 && "Opcode lógico desconhecido");
            return;
    }

    cpu.memory[target] = 0x0F;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    /* AND: F0 & 0F = 00 */
    if (opcode == 0x35 || opcode == 0x3D ||
        opcode == 0x39 || opcode == 0x21 ||
        opcode == 0x31) {

        assert(cpu.a == 0x00);
        assert(cpu_get_flag(&cpu, FLAG_Z));
        assert(!cpu_get_flag(&cpu, FLAG_N));
    }
    /* ORA: F0 | 0F = FF */
    else if (opcode == 0x15 || opcode == 0x1D ||
             opcode == 0x19 || opcode == 0x01 ||
             opcode == 0x11) {

        assert(cpu.a == 0xFF);
        assert(!cpu_get_flag(&cpu, FLAG_Z));
        assert(cpu_get_flag(&cpu, FLAG_N));
    }
    /* EOR: F0 ^ 0F = FF */
    else {
        assert(cpu.a == 0xFF);
        assert(!cpu_get_flag(&cpu, FLAG_Z));
        assert(cpu_get_flag(&cpu, FLAG_N));
    }

    assert(cpu.cycles == expected_cycles);

    if (opcode == 0x3D || opcode == 0x1D ||
        opcode == 0x39 || opcode == 0x19 ||
        opcode == 0x5D || opcode == 0x59) {
        assert(cpu.pc == 0x8003);
    } else {
        assert(cpu.pc == 0x8002);
    }
}

static void test_logic_addressing_modes(void) {
    /* AND */
    run_logic_addressing_case(0x35);
    run_logic_addressing_case(0x3D);
    run_logic_addressing_case(0x39);
    run_logic_addressing_case(0x21);
    run_logic_addressing_case(0x31);

    /* ORA */
    run_logic_addressing_case(0x15);
    run_logic_addressing_case(0x1D);
    run_logic_addressing_case(0x19);
    run_logic_addressing_case(0x01);
    run_logic_addressing_case(0x11);

    /* EOR */
    run_logic_addressing_case(0x55);
    run_logic_addressing_case(0x5D);
    run_logic_addressing_case(0x59);
    run_logic_addressing_case(0x41);
    run_logic_addressing_case(0x51);

    printf("[OK] AND, ORA e EOR - modos adicionais\n");
}


static void test_addressing_modes(void) {
    CPU cpu;
    cpu_init(&cpu);

    /* LDA Zero Page,Y */
    cpu.y = 2;
    cpu.memory[0x8000] = 0xB6;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0042] = 0x55;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.x == 0x55);
    assert(cpu.cycles == 4);

    /* LDA Absolute,Y */
    cpu_init(&cpu);
    cpu.y = 1;
    cpu.memory[0x8000] = 0xB9;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2001] = 0x66;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x66);
    assert(cpu.cycles == 4);

    /* LDA Indirect,X */
    cpu_init(&cpu);
    cpu.x = 4;
    cpu.memory[0x8000] = 0xA1;
    cpu.memory[0x8001] = 0x20;
    cpu.memory[0x0024] = 0x00;
    cpu.memory[0x0025] = 0x30;
    cpu.memory[0x3000] = 0x77;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x77);
    assert(cpu.cycles == 6);

    /* LDA Indirect,Y */
    cpu_init(&cpu);
    cpu.y = 2;
    cpu.memory[0x8000] = 0xB1;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0x00;
    cpu.memory[0x0041] = 0x30;
    cpu.memory[0x3002] = 0x88;
    cpu.pc = 0x8000;

        /* Absolute,Y com cruzamento de página */
    cpu_init(&cpu);
    cpu.y = 1;
    cpu.memory[0x8000] = 0xB9;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2100] = 0x99;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x99);
    assert(cpu.cycles == 5);

    /* Indirect,Y com cruzamento de página */
    cpu_init(&cpu);
    cpu.y = 1;
    cpu.memory[0x8000] = 0xB1;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0xFF;
    cpu.memory[0x0041] = 0x20;
    cpu.memory[0x2100] = 0xAA;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0xAA);
    assert(cpu.cycles == 6);

    /* Indirect,X com wrap-around da página zero */
    cpu_init(&cpu);
    cpu.x = 1;
    cpu.memory[0x8000] = 0xA1;
    cpu.memory[0x8001] = 0xFE;
    cpu.memory[0x00FF] = 0x00;
    cpu.memory[0x0000] = 0x30;
    cpu.memory[0x3000] = 0xBB;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0xBB);
    assert(cpu.cycles == 6);

    /* Indirect,Y com wrap-around da página zero */
    cpu_init(&cpu);
    cpu.y = 0;
    cpu.memory[0x8000] = 0xB1;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x00FF] = 0x00;
    cpu.memory[0x0000] = 0x30;
    cpu.memory[0x3000] = 0xCC;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0xCC);
    assert(cpu.cycles == 5);

    printf("[OK] Cruzamento de página e wrap-around\n");
    printf("[OK] Modos de endereçamento adicionais\n");
}

/* Testes LDY */
static void test_ldy(void) {
    CPU cpu;

    /* LDY imediato */
    cpu_init(&cpu);
    cpu.memory[0x8000] = 0xA0;
    cpu.memory[0x8001] = 0x42;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.y == 0x42);
    assert(cpu.cycles == 2);
    printf("[OK] LDY imediato\n");


    /* LDY Zero Page */
    cpu_init(&cpu);
    cpu.memory[0x8000] = 0xA4;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0x75;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.y == 0x75);
    assert(cpu.cycles == 3);
    printf("[OK] LDY Zero Page\n");


    /* LDY Zero Page,X */
    cpu_init(&cpu);
    cpu.x = 5;
    cpu.memory[0x8000] = 0xB4;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0045] = 0x55;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.y == 0x55);
    assert(cpu.cycles == 4);
    printf("[OK] LDY Zero Page,X\n");


    /* LDY Absolute */
    cpu_init(&cpu);
    cpu.memory[0x8000] = 0xAC;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2000] = 0x80;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.y == 0x80);
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(cpu.cycles == 4);
    printf("[OK] LDY Absolute\n");


    /* LDY Absolute,X sem cruzamento */
    cpu_init(&cpu);
    cpu.x = 1;
    cpu.memory[0x8000] = 0xBC;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2001] = 0x33;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.y == 0x33);
    assert(cpu.cycles == 4);
    printf("[OK] LDY Absolute,X\n");


    /* LDY Absolute,X com cruzamento de página */
    cpu_init(&cpu);
    cpu.x = 1;
    cpu.memory[0x8000] = 0xBC;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2100] = 0x66;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.y == 0x66);
    assert(cpu.cycles == 5);
    printf("[OK] LDY cruzamento de página\n");
}

/* Testes STX e STY */
static void test_stx_sty(void) {
    CPU cpu;

    /* STX Zero Page */
    cpu_init(&cpu);
    cpu.x = 0x42;
    cpu.memory[0x8000] = 0x86;
    cpu.memory[0x8001] = 0x40;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x0040] == 0x42);
    assert(cpu.cycles == 3);
    printf("[OK] STX Zero Page\n");

    /* STX Zero Page,Y */
    cpu_init(&cpu);
    cpu.x = 0x55;
    cpu.y = 5;
    cpu.memory[0x8000] = 0x96;
    cpu.memory[0x8001] = 0x40;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x0045] == 0x55);
    assert(cpu.cycles == 4);
    printf("[OK] STX Zero Page,Y\n");

    /* STX Absolute */
    cpu_init(&cpu);
    cpu.x = 0x77;
    cpu.memory[0x8000] = 0x8E;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x2000] == 0x77);
    assert(cpu.cycles == 4);
    printf("[OK] STX Absolute\n");

    /* STY Zero Page */
    cpu_init(&cpu);
    cpu.y = 0x33;
    cpu.memory[0x8000] = 0x84;
    cpu.memory[0x8001] = 0x40;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x0040] == 0x33);
    assert(cpu.cycles == 3);
    printf("[OK] STY Zero Page\n");

    /* STY Zero Page,X */
    cpu_init(&cpu);
    cpu.y = 0x66;
    cpu.x = 5;
    cpu.memory[0x8000] = 0x94;
    cpu.memory[0x8001] = 0x40;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x0045] == 0x66);
    assert(cpu.cycles == 4);
    printf("[OK] STY Zero Page,X\n");

    /* STY Absolute */
    cpu_init(&cpu);
    cpu.y = 0x88;
    cpu.memory[0x8000] = 0x8C;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x2000] == 0x88);
    assert(cpu.cycles == 4);
    printf("[OK] STY Absolute\n");
}

/* Testes STA */
static void test_sta(void) {
    CPU cpu;

    /* STA Zero Page */
    cpu_init(&cpu);
    cpu.a = 0x42;
    cpu.memory[0x8000] = 0x85;
    cpu.memory[0x8001] = 0x40;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x0040] == 0x42);
    assert(cpu.cycles == 3);
    printf("[OK] STA Zero Page\n");

    /* STA Zero Page,X */
    cpu_init(&cpu);
    cpu.a = 0x55;
    cpu.x = 5;
    cpu.memory[0x8000] = 0x95;
    cpu.memory[0x8001] = 0x40;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x0045] == 0x55);
    assert(cpu.cycles == 4);
    printf("[OK] STA Zero Page,X\n");

    /* STA Absolute */
    cpu_init(&cpu);
    cpu.a = 0x66;
    cpu.memory[0x8000] = 0x8D;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x2000] == 0x66);
    assert(cpu.cycles == 4);
    printf("[OK] STA Absolute\n");

    /* STA Absolute,X */
    cpu_init(&cpu);
    cpu.a = 0x77;
    cpu.x = 1;
    cpu.memory[0x8000] = 0x9D;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x2001] == 0x77);
    assert(cpu.cycles == 5);
    printf("[OK] STA Absolute,X\n");

    /* STA Absolute,Y */
    cpu_init(&cpu);
    cpu.a = 0x88;
    cpu.y = 2;
    cpu.memory[0x8000] = 0x99;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x2002] == 0x88);
    assert(cpu.cycles == 5);
    printf("[OK] STA Absolute,Y\n");

    /* STA Indirect,X */
    cpu_init(&cpu);
    cpu.a = 0x99;
    cpu.x = 4;
    cpu.memory[0x8000] = 0x81;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0044] = 0x00;
    cpu.memory[0x0045] = 0x30;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x3000] == 0x99);
    assert(cpu.cycles == 6);
    printf("[OK] STA Indirect,X\n");

    /* STA Indirect,Y */
    cpu_init(&cpu);
    cpu.a = 0xAA;
    cpu.y = 3;
    cpu.memory[0x8000] = 0x91;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0x00;
    cpu.memory[0x0041] = 0x30;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.memory[0x3003] == 0xAA);
    assert(cpu.cycles == 6);
    printf("[OK] STA Indirect,Y\n");
}

static void test_adc_flags(void) {
    CPU cpu;

    /* Carry */
    cpu_init(&cpu);
    cpu.a = 0xFF;
    cpu.memory[0x8000] = 0x69;
    cpu.memory[0x8001] = 0x01;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x00);
    assert(cpu_get_flag(&cpu, FLAG_C));
    assert(cpu_get_flag(&cpu, FLAG_Z));
    printf("[OK] ADC Carry e Zero\n");

    /* Negative */
    cpu_init(&cpu);
    cpu.a = 0x40;
    cpu.memory[0x8000] = 0x69;
    cpu.memory[0x8001] = 0x40;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x80);
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(cpu_get_flag(&cpu, FLAG_V));
    printf("[OK] ADC Negative e Overflow\n");

    /* Overflow não deve ser ativado */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.memory[0x8000] = 0x69;
    cpu.memory[0x8001] = 0x20;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x30);
    assert(!cpu_get_flag(&cpu, FLAG_V));
    assert(!cpu_get_flag(&cpu, FLAG_C));
    printf("[OK] ADC sem Overflow\n");
}

/* Testes dos modos de endereçamento do ADC */
static void test_adc_addressing_modes(void) {
    CPU cpu;

    /* ADC Zero Page */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.memory[0x8000] = 0x65;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 3);
    printf("[OK] ADC Zero Page\n");


    /* ADC Zero Page,X */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.x = 0x05;
    cpu.memory[0x8000] = 0x75;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0045] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 4);
    printf("[OK] ADC Zero Page,X\n");


    /* ADC Absolute */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.memory[0x8000] = 0x6D;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2000] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 4);
    printf("[OK] ADC Absolute\n");


    /* ADC Absolute,X */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.x = 1;
    cpu.memory[0x8000] = 0x7D;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2001] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 4);
    printf("[OK] ADC Absolute,X\n");


    /* ADC Absolute,Y */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.y = 1;
    cpu.memory[0x8000] = 0x79;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2001] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 4);
    printf("[OK] ADC Absolute,Y\n");


    /* ADC Indirect,X */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.x = 4;
    cpu.memory[0x8000] = 0x61;
    cpu.memory[0x8001] = 0x20;

    cpu.memory[0x24] = 0x00;
    cpu.memory[0x25] = 0x30;
    cpu.memory[0x3000] = 0x05;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 6);
    printf("[OK] ADC Indirect,X\n");


    /* ADC Indirect,Y com cruzamento de página */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.y = 1;
    cpu.memory[0x8000] = 0x71;
    cpu.memory[0x8001] = 0x40;

    cpu.memory[0x40] = 0xFF;
    cpu.memory[0x41] = 0x30;
    cpu.memory[0x3100] = 0x05;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 6);
    printf("[OK] ADC Indirect,Y com cruzamento de página\n");
}

static void test_adc_page_crossing(void) {
    CPU cpu;

    /* ADC Absolute,X */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.x = 1;

    cpu.memory[0x8000] = 0x7D;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2100] = 0x05;

    cpu.pc = 0x8000;
    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 5);

    printf("[OK] ADC Absolute,X com cruzamento de página\n");


    /* ADC Absolute,Y */
    cpu_init(&cpu);
    cpu.a = 0x10;
    cpu.y = 1;

    cpu.memory[0x8000] = 0x79;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2100] = 0x05;

    cpu.pc = 0x8000;
    cpu_step(&cpu);

    assert(cpu.a == 0x15);
    assert(cpu.cycles == 5);

    printf("[OK] ADC Absolute,Y com cruzamento de página\n");
}

/* Testes da instrução SBC */
static void test_sbc_basic(void) {
    CPU cpu;

    /* Subtração simples: 10 - 3 = 7 */
    cpu_init(&cpu);
    cpu.a = 10;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xE9;
    cpu.memory[0x8001] = 3;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 7);
    assert(cpu_get_flag(&cpu, FLAG_C));
    assert(!cpu_get_flag(&cpu, FLAG_Z));
    assert(!cpu_get_flag(&cpu, FLAG_N));
    assert(cpu.cycles == 2);

    printf("[OK] SBC subtração simples\n");


    /* Empréstimo: 10 - 3 - 1 = 6 */
    cpu_init(&cpu);
    cpu.a = 10;
    cpu_set_flag(&cpu, FLAG_C, false);

    cpu.memory[0x8000] = 0xE9;
    cpu.memory[0x8001] = 3;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 6);
    assert(cpu_get_flag(&cpu, FLAG_C));

    printf("[OK] SBC com empréstimo inicial\n");


    /* Resultado zero: 10 - 10 = 0 */
    cpu_init(&cpu);
    cpu.a = 10;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xE9;
    cpu.memory[0x8001] = 10;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0);
    assert(cpu_get_flag(&cpu, FLAG_Z));
    assert(cpu_get_flag(&cpu, FLAG_C));

    printf("[OK] SBC resultado Zero\n");


    /* Resultado negativo: 5 - 10 = -5 */
    cpu_init(&cpu);
    cpu.a = 5;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xE9;
    cpu.memory[0x8001] = 10;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0xFB);
    assert(cpu_get_flag(&cpu, FLAG_N));
    assert(!cpu_get_flag(&cpu, FLAG_C));

    printf("[OK] SBC resultado Negative\n");


    /* Overflow: 0x80 - 0x01 = 0x7F */
    cpu_init(&cpu);
    cpu.a = 0x80;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xE9;
    cpu.memory[0x8001] = 0x01;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x7F);
    assert(cpu_get_flag(&cpu, FLAG_V));

    printf("[OK] SBC Overflow\n");
}

static void test_sbc_addressing_basic(void) {
    CPU cpu;

    /* SBC Zero Page */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xE5;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0040] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 3);
    printf("[OK] SBC Zero Page\n");


    /* SBC Zero Page,X */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu.x = 5;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xF5;
    cpu.memory[0x8001] = 0x40;
    cpu.memory[0x0045] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 4);
    printf("[OK] SBC Zero Page,X\n");


    /* SBC Absolute */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xED;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2000] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 4);
    printf("[OK] SBC Absolute\n");
}

static void test_sbc_addressing_advanced(void) {
    CPU cpu;

    /* SBC Absolute,X */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu.x = 1;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xFD;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2001] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 4);
    printf("[OK] SBC Absolute,X\n");


    /* SBC Absolute,Y */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu.y = 1;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xF9;
    cpu.memory[0x8001] = 0x00;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2001] = 0x05;
    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 4);
    printf("[OK] SBC Absolute,Y\n");


    /* SBC Indirect,X */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu.x = 4;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xE1;
    cpu.memory[0x8001] = 0x20;

    cpu.memory[0x24] = 0x00;
    cpu.memory[0x25] = 0x30;
    cpu.memory[0x3000] = 0x05;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 6);
    printf("[OK] SBC Indirect,X\n");


    /* SBC Indirect,Y */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu.y = 1;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xF1;
    cpu.memory[0x8001] = 0x40;

    cpu.memory[0x40] = 0x00;
    cpu.memory[0x41] = 0x30;
    cpu.memory[0x3001] = 0x05;

    cpu.pc = 0x8000;

    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 5);
    printf("[OK] SBC Indirect,Y\n");
}

static void test_sbc_page_crossing(void) {
    CPU cpu;

    /* SBC Absolute,X */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu.x = 1;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xFD;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2100] = 0x05;

    cpu.pc = 0x8000;
    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 5);

    printf("[OK] SBC Absolute,X com cruzamento de página\n");


    /* SBC Absolute,Y */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu.y = 1;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xF9;
    cpu.memory[0x8001] = 0xFF;
    cpu.memory[0x8002] = 0x20;
    cpu.memory[0x2100] = 0x05;

    cpu.pc = 0x8000;
    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 5);

    printf("[OK] SBC Absolute,Y com cruzamento de página\n");


    /* SBC Indirect,Y */
    cpu_init(&cpu);
    cpu.a = 0x20;
    cpu.y = 1;
    cpu_set_flag(&cpu, FLAG_C, true);

    cpu.memory[0x8000] = 0xF1;
    cpu.memory[0x8001] = 0x40;

    cpu.memory[0x40] = 0xFF;
    cpu.memory[0x41] = 0x30;
    cpu.memory[0x3100] = 0x05;

    cpu.pc = 0x8000;
    cpu_step(&cpu);

    assert(cpu.a == 0x1B);
    assert(cpu.cycles == 6);

    printf("[OK] SBC Indirect,Y com cruzamento de página\n");
}


static void test_memory_modify_opcodes(void) {
    static const uint8_t opcodes[6][4] = {
        /* ASL */
        {0x06, 0x16, 0x0E, 0x1E},
        /* ROL */
        {0x26, 0x36, 0x2E, 0x3E},
        /* LSR */
        {0x46, 0x56, 0x4E, 0x5E},
        /* ROR */
        {0x66, 0x76, 0x6E, 0x7E},
        /* DEC */
        {0xC6, 0xD6, 0xCE, 0xDE},
        /* INC */
        {0xE6, 0xF6, 0xEE, 0xFE}
    };

    static const uint8_t initial_values[6] = {
        0x81, 0x80, 0x03, 0x01, 0x01, 0xFF
    };

    static const uint8_t expected_values[6] = {
        0x02, 0x01, 0x01, 0x80, 0x00, 0x00
    };

    static const unsigned int expected_cycles[4] = {
        5, 6, 6, 7
    };

    for (int operation = 0; operation < 6; operation++) {
        for (int mode = 0; mode < 4; mode++) {
            CPU cpu;
            cpu_init(&cpu);

            cpu.pc = 0x8000;
            cpu.x = 1;

            /* Carry inicial ligado */
            cpu_set_flag(&cpu, FLAG_C, true);

            cpu.memory[0x8000] = opcodes[operation][mode];

            uint16_t target;

            if (mode == 0) {
                /* Zero Page */
                target = 0x0040;
                cpu.memory[0x8001] = 0x40;
            }
            else if (mode == 1) {
                /* Zero Page,X */
                target = 0x0041;
                cpu.memory[0x8001] = 0x40;
            }
            else if (mode == 2) {
                /* Absolute */
                target = 0x2000;
                cpu.memory[0x8001] = 0x00;
                cpu.memory[0x8002] = 0x20;
            }
            else {
                /* Absolute,X com cruzamento de página */
                target = 0x2100;
                cpu.memory[0x8001] = 0xFF;
                cpu.memory[0x8002] = 0x20;
            }

            cpu.memory[target] = initial_values[operation];

            cpu_step(&cpu);

            assert(cpu.memory[target] == expected_values[operation]);
            assert(cpu.cycles == expected_cycles[mode]);

            assert(cpu_get_flag(&cpu, FLAG_C));

            assert(
                cpu_get_flag(&cpu, FLAG_N) ==
                ((expected_values[operation] & 0x80) != 0)
            );

            assert(
                cpu_get_flag(&cpu, FLAG_Z) ==
                (expected_values[operation] == 0)
            );

            assert(cpu.pc == (mode < 2 ? 0x8002 : 0x8003));
        }
    }

    printf("[OK] ASL, ROL, LSR, ROR, DEC e INC - 24 opcodes na memória\n");
}


int main(void) {
    printf("=== NES Emulator - CPU Tests ===\n\n");

    test_registers();
    test_flags();
    test_stack();
    test_lda();
    test_adc();
    test_asl();
    test_rol();
    test_inc();
    test_dec();
    test_jsr_rts();
    test_lsr();
    test_ror();
    test_bit();
    test_brk();
    test_rti();
    test_nmi();
    test_irq();
    test_nmi_priority();
    test_transfer_instructions();
    test_increment_decrement();
    test_flag_instructions();
    test_compare_instructions();
    test_compare_addressing_modes();
    test_compare_page_crossing();
    test_logic_instructions();
    test_logic_addressing_modes();
    test_addressing_modes();
    test_lda_zero_page();
    test_lda_absolute_x();
    test_page_crossing();
    test_ldy();
    test_sta();
    test_adc_flags();
    test_adc_addressing_modes();
    test_adc_page_crossing();
    test_sbc_basic();
    test_sbc_addressing_basic();
    test_sbc_addressing_advanced();
    test_sbc_page_crossing();

    test_lda_zero_page();
    test_lda_absolute_x();
    test_page_crossing();
    test_stx_sty();
    test_memory_modify_opcodes();

    printf("\nTodos os testes passaram!\n");

    return 0;
}
