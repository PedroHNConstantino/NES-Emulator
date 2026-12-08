
#include "cpu.h"
#include "ppu.h"
#include "apu.h"

#include <string.h>

/* ============================================================
   SINCRONIZAÇÃO DOS CICLOS
   ============================================================ */

void cpu_clock_cycles(CPU *cpu, uint32_t cycles) {

    if (cpu == NULL || cycles == 0) {
        return;
    }

    if (!cpu->stepping) {
        return;
    }

    cpu->clocked_cycles += cycles;

    /*
     * APU: um clock para cada ciclo da CPU.
     */
    if (cpu->bus != NULL) {

        for (uint32_t i = 0; i < cycles; i++) {
            apu_clock(&cpu->bus->apu);
        }
    }

    /*
     * PPU: três clocks para cada ciclo da CPU.
     */
    if (cpu->bus != NULL && cpu->bus->ppu != NULL) {

        ppu_step(
            cpu->bus->ppu,
            cycles * 3
        );
    }
}

/* ============================================================
   MEMÓRIA
   ============================================================ */

uint8_t cpu_read(CPU *cpu, uint16_t address) {

    if (cpu == NULL) {
        return 0;
    }

    if (cpu->bus != NULL) {

        uint8_t value = bus_read(cpu->bus, address);

        cpu_clock_cycles(cpu, 1);

        return value;
    }

    return cpu->memory[address];
}

void cpu_write(CPU *cpu, uint16_t address, uint8_t value) {

    if (cpu == NULL) {
        return;
    }

    if (cpu->bus != NULL) {

        bus_write(cpu->bus, address, value);

        cpu_clock_cycles(cpu, 1);

        return;
    }

    cpu->memory[address] = value;
}

/* ============================================================
   INICIALIZAÇÃO
   ============================================================ */

void cpu_init(CPU *cpu) {

    if (cpu == NULL) {
        return;
    }

    memset(cpu, 0, sizeof(CPU));

    cpu->sp = 0xFD;
    cpu->status = FLAG_I | FLAG_U;
}

/* ============================================================
   RESET
   ============================================================ */

void cpu_reset(CPU *cpu) {

    if (cpu == NULL) {
        return;
    }

    cpu->a = 0;
    cpu->x = 0;
    cpu->y = 0;

    cpu->sp = 0xFD;

    cpu->status = FLAG_I | FLAG_U;

    cpu->jammed = false;

    cpu->stepping = false;
    cpu->clocked_cycles = 0;

    cpu->cycles += 7;

    uint8_t low = cpu_read(cpu, 0xFFFC);
    uint8_t high = cpu_read(cpu, 0xFFFD);

    cpu->pc = (uint16_t)(
        low | ((uint16_t)high << 8)
    );

    cpu->nmi_pending = false;
    cpu->irq_pending = false;
}

/* ============================================================
   PILHA
   ============================================================ */

void cpu_push(CPU *cpu, uint8_t value) {

    cpu_write(
        cpu,
        CPU_STACK_START + cpu->sp,
        value
    );

    cpu->sp--;
}

uint8_t cpu_pop(CPU *cpu) {

    cpu->sp++;

    return cpu_read(
        cpu,
        CPU_STACK_START + cpu->sp
    );
}

/* ============================================================
   FLAGS
   ============================================================ */

void cpu_set_flag(CPU *cpu, uint8_t flag, bool value) {

    if (cpu == NULL) {
        return;
    }

    if (value) {
        cpu->status |= flag;
    } else {
        cpu->status &= (uint8_t)~flag;
    }

    cpu->status |= FLAG_U;
}

bool cpu_get_flag(const CPU *cpu, uint8_t flag) {

    if (cpu == NULL) {
        return false;
    }

    return (cpu->status & flag) != 0;
}

void cpu_update_zero_negative(CPU *cpu, uint8_t value) {

    cpu_set_flag(cpu, FLAG_Z, value == 0);

    cpu_set_flag(
        cpu,
        FLAG_N,
        (value & 0x80) != 0
    );
}

/* ============================================================
   INTERRUPÇÕES
   ============================================================ */

void cpu_request_nmi(CPU *cpu) {

    if (cpu == NULL) {
        return;
    }

    cpu->nmi_pending = true;
}

void cpu_request_irq(CPU *cpu) {

    if (cpu == NULL) {
        return;
    }

    cpu->irq_pending = true;
}

bool cpu_handle_interrupt(CPU *cpu) {

    if (cpu == NULL) {
        return false;
    }

    uint16_t vector;

    /* NMI possui prioridade. */
    if (cpu->nmi_pending) {

        cpu->nmi_pending = false;
        vector = 0xFFFA;
    }

    /* IRQ só é atendida se I estiver desativada. */
    else if (
        cpu->irq_pending &&
        !cpu_get_flag(cpu, FLAG_I)
    ) {

        cpu->irq_pending = false;
        vector = 0xFFFE;
    }

    else {
        return false;
    }

    cpu_read(cpu, cpu->pc);
    cpu_read(cpu, cpu->pc);

    cpu_push(cpu, (uint8_t)(cpu->pc >> 8));
    cpu_push(cpu, (uint8_t)cpu->pc);

    uint8_t saved_status =
        (cpu->status & (uint8_t)~FLAG_B) | FLAG_U;

    cpu_push(cpu, saved_status);

    cpu_set_flag(cpu, FLAG_I, true);

    uint8_t low = cpu_read(cpu, vector);
    uint8_t high = cpu_read(cpu, vector + 1);

    cpu->pc = (uint16_t)(
        low | ((uint16_t)high << 8)
    );

    cpu->cycles += 7;

    return true;
}
