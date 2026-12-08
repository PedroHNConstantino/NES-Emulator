
#ifndef NES_CPU_H
#define NES_CPU_H

#include <stdint.h>
#include <stdbool.h>
#include "bus.h"

#define CPU_MEMORY_SIZE 65536
#define CPU_STACK_START 0x0100

/* Flags do processador */
#define FLAG_C 0x01
#define FLAG_Z 0x02
#define FLAG_I 0x04
#define FLAG_D 0x08
#define FLAG_B 0x10
#define FLAG_U 0x20
#define FLAG_V 0x40
#define FLAG_N 0x80

typedef struct {
    uint8_t a;
    uint8_t x;
    uint8_t y;
    uint8_t sp;

    uint16_t pc;

    uint8_t status;

    uint64_t cycles;

    uint8_t memory[CPU_MEMORY_SIZE];

    bool jammed;
    bool nmi_pending;
    bool irq_pending;

    bool stepping;

    uint32_t clocked_cycles;

    Bus *bus;

} CPU;

/* Inicializacao */
void cpu_init(CPU *cpu);
void cpu_reset(CPU *cpu);

/* Execucao */
void cpu_step(CPU *cpu);

/* Memoria */
uint8_t cpu_read(CPU *cpu, uint16_t address);
void cpu_write(CPU *cpu, uint16_t address, uint8_t value);

/* Pilha */
void cpu_push(CPU *cpu, uint8_t value);
uint8_t cpu_pop(CPU *cpu);

/* Flags */
void cpu_set_flag(CPU *cpu, uint8_t flag, bool value);
bool cpu_get_flag(const CPU *cpu, uint8_t flag);
void cpu_update_zero_negative(CPU *cpu, uint8_t value);

/* Interrupcoes */
void cpu_request_nmi(CPU *cpu);
void cpu_request_irq(CPU *cpu);
bool cpu_handle_interrupt(CPU *cpu);
void cpu_clock_cycles(CPU *cpu, uint32_t cycles);

#endif
