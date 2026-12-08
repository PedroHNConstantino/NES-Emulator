
#include "apu.h"

#include <string.h>
#include <math.h>

/* ============================================================
   CONSTANTES
   ============================================================ */

static const uint8_t length_table[32] = {
    10, 254, 20, 2, 40, 4, 80, 6,
    160, 8, 60, 10, 14, 12, 26, 14,
    12, 16, 24, 18, 48, 20, 96, 22,
    192, 24, 72, 26, 16, 28, 32, 30
};

static const uint8_t duty_table[4][8] = {
    {0, 1, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 1, 0, 0, 0},
    {1, 0, 0, 1, 1, 1, 1, 1}
};

static const uint8_t triangle_table[32] = {
    15, 14, 13, 12, 11, 10, 9, 8,
    7, 6, 5, 4, 3, 2, 1, 0,
    0, 1, 2, 3, 4, 5, 6, 7,
    8, 9, 10, 11, 12, 13, 14, 15
};

static const uint16_t noise_period_table[16] = {
    4, 8, 16, 32, 64, 96, 128, 160,
    202, 254, 380, 508, 762, 1016, 2034, 4068
};

static const uint16_t dmc_period_table[16] = {
    428, 380, 340, 320, 286, 254, 226, 214,
    190, 160, 142, 128, 106, 85, 72, 54
};

/* ============================================================
   BUFFER CIRCULAR DE AUDIO
   ============================================================ */

static void apu_push_sample(APU *apu, int16_t sample) {
    if (apu->audio_sample_count >= APU_BUFFER_SIZE) {
        /* Descarta a amostra mais antiga. */
        apu->audio_read_position =
            (apu->audio_read_position + 1) % APU_BUFFER_SIZE;

        apu->audio_sample_count--;
    }

    apu->audio_buffer[apu->audio_write_position] = sample;

    apu->audio_write_position =
        (apu->audio_write_position + 1) % APU_BUFFER_SIZE;

    apu->audio_sample_count++;
}

static void apu_generate_one_sample(APU *apu) {
    float output = apu_mix_output(apu);

    if (output > 1.0f) {
        output = 1.0f;
    }

    if (output < 0.0f) {
        output = 0.0f;
    }

    apu->sample = output;

    /*
     * Converte a saída para PCM assinado de 16 bits.
     * O silêncio resulta em zero.
     */
    int16_t pcm = (int16_t)(output * 32767.0f);

    apu_push_sample(apu, pcm);
}

/* ============================================================
   ENVELOPES
   ============================================================ */

static void clock_envelope(
    uint8_t *volume,
    uint8_t *decay,
    uint8_t *divider,
    bool *start,
    bool loop,
    bool constant
) {
    if (*start) {
        *start = false;
        *decay = 15;
        *divider = *volume;
        return;
    }

    if (*divider > 0) {
        (*divider)--;
        return;
    }

    *divider = *volume;

    if (*decay > 0) {
        (*decay)--;
    } else if (loop) {
        *decay = 15;
    }

    (void)constant;
}

/* ============================================================
   COMPRIMENTO DAS NOTAS
   ============================================================ */

static void clock_length_counter(APU *apu) {
    APU_Pulse *pulses[] = {
        &apu->pulse1,
        &apu->pulse2
    };

    for (int i = 0; i < 2; i++) {
        APU_Pulse *pulse = pulses[i];

        if (pulse->length_counter > 0 &&
            !pulse->envelope_loop) {
            pulse->length_counter--;
        }
    }

    if (apu->triangle.length_counter > 0 &&
        !apu->triangle.control_flag) {
        apu->triangle.length_counter--;
    }

    if (apu->noise.length_counter > 0 &&
        !apu->noise.envelope_loop) {
        apu->noise.length_counter--;
    }
}

/* ============================================================
   SWEEP
   ============================================================ */

static void clock_sweep(APU_Pulse *pulse, bool channel_one) {
    if (pulse->sweep_divider == 0 &&
        pulse->sweep_enabled &&
        pulse->sweep_shift > 0) {

        uint16_t change =
            pulse->timer_period >> pulse->sweep_shift;

        int target;

        if (pulse->sweep_negate) {
            target = pulse->timer_period - change;

            if (channel_one) {
                target--;
            }
        } else {
            target = pulse->timer_period + change;
        }

        if (target >= 0 && target <= 0x7FF) {
            pulse->timer_period = (uint16_t)target;
        }
    }

    if (pulse->sweep_divider == 0 ||
        pulse->sweep_reload) {

        pulse->sweep_divider = pulse->sweep_period;
        pulse->sweep_reload = false;

    } else {
        pulse->sweep_divider--;
    }
}

/* ============================================================
   TIMER DOS CANAIS
   ============================================================ */

void apu_clock_timer(APU *apu) {
    if (!apu) {
        return;
    }

    APU_Pulse *pulses[] = {
        &apu->pulse1,
        &apu->pulse2
    };

    for (int i = 0; i < 2; i++) {
        APU_Pulse *pulse = pulses[i];

        if (pulse->timer == 0) {
            pulse->timer = pulse->timer_period;

            pulse->sequence =
                (pulse->sequence + 1) & 7;

        } else {
            pulse->timer--;
        }
    }

    if (apu->triangle.timer == 0) {
        apu->triangle.timer =
            apu->triangle.timer_period;

        if (apu->triangle.length_counter > 0 &&
            apu->triangle.linear_counter > 0 &&
            apu->triangle.timer_period > 1) {

            apu->triangle.sequence =
                (apu->triangle.sequence + 1) & 31;
        }

    } else {
        apu->triangle.timer--;
    }

    if (apu->noise.timer == 0) {
        apu->noise.timer =
            apu->noise.timer_period;

        uint16_t feedback;

        if (apu->noise.mode) {
            feedback =
                (apu->noise.shift_register ^
                 (apu->noise.shift_register >> 6)) & 1;
        } else {
            feedback =
                (apu->noise.shift_register ^
                 (apu->noise.shift_register >> 1)) & 1;
        }

        apu->noise.shift_register >>= 1;

        apu->noise.shift_register |= feedback << 14;

    } else {
        apu->noise.timer--;
    }

    if (apu->dmc.timer == 0) {
        apu->dmc.timer =
            apu->dmc.timer_period;

        if (!apu->dmc.silence) {
            if (apu->dmc.shift_register & 1) {
                if (apu->dmc.output_level <= 125) {
                    apu->dmc.output_level += 2;
                }
            } else {
                if (apu->dmc.output_level >= 2) {
                    apu->dmc.output_level -= 2;
                }
            }
        }

        apu->dmc.shift_register >>= 1;

        if (apu->dmc.bits_remaining > 0) {
            apu->dmc.bits_remaining--;
        }

        if (apu->dmc.bits_remaining == 0) {
            apu->dmc.bits_remaining = 8;

            if (apu->dmc.bytes_remaining > 0) {
                apu->dmc.shift_register =
                    apu->dmc.sample_buffer;

                apu->dmc.silence = false;

                apu->dmc.bytes_remaining--;

            } else {
                apu->dmc.silence = true;
            }
        }

    } else {
        apu->dmc.timer--;
    }
}

/* ============================================================
   FRAME COUNTER
   ============================================================ */

void apu_clock_frame(APU *apu) {
    if (!apu) {
        return;
    }

    apu->frame_counter++;

    if (apu->frame_counter >=
        (uint32_t)(APU_CPU_FREQUENCY / APU_FRAME_COUNTER_RATE)) {

        apu->frame_counter = 0;

        clock_envelope(
            &apu->pulse1.envelope_volume,
            &apu->pulse1.envelope_decay,
            &apu->pulse1.envelope_divider,
            &apu->pulse1.envelope_start,
            apu->pulse1.envelope_loop,
            apu->pulse1.envelope_constant
        );

        clock_envelope(
            &apu->pulse2.envelope_volume,
            &apu->pulse2.envelope_decay,
            &apu->pulse2.envelope_divider,
            &apu->pulse2.envelope_start,
            apu->pulse2.envelope_loop,
            apu->pulse2.envelope_constant
        );

        clock_envelope(
            &apu->noise.envelope_volume,
            &apu->noise.envelope_decay,
            &apu->noise.envelope_divider,
            &apu->noise.envelope_start,
            apu->noise.envelope_loop,
            apu->noise.envelope_constant
        );

        if (!apu->triangle.control_flag &&
            apu->triangle.linear_counter > 0) {

            apu->triangle.linear_counter--;
        }

        if (apu->triangle.linear_reload) {
            apu->triangle.linear_counter =
                apu->triangle.linear_reload_value;
        }

        if (!apu->triangle.control_flag) {
            apu->triangle.linear_reload = false;
        }

        clock_length_counter(apu);

        clock_sweep(&apu->pulse1, true);
        clock_sweep(&apu->pulse2, false);
    }
}

/* ============================================================
   MISTURA DOS CANAIS
   ============================================================ */

float apu_mix_output(const APU *apu) {
    if (!apu) {
        return 0.0f;
    }

    float pulse1 = 0.0f;
    float pulse2 = 0.0f;
    float triangle = 0.0f;
    float noise = 0.0f;
    float dmc = 0.0f;

    const APU_Pulse *pulses[] = {
        &apu->pulse1,
        &apu->pulse2
    };

    float pulse_outputs[2] = {0.0f, 0.0f};

    for (int i = 0; i < 2; i++) {
        const APU_Pulse *p = pulses[i];

        if (p->enabled &&
            p->length_counter > 0 &&
            p->timer_period >= 8 &&
            p->timer_period <= 0x7FF) {

            uint8_t volume =
                p->envelope_constant
                ? p->envelope_volume
                : p->envelope_decay;

            if (p->duty < 4 &&
                duty_table[p->duty][p->sequence]) {

                pulse_outputs[i] = (float)volume;
            }
        }
    }

    pulse1 = pulse_outputs[0];
    pulse2 = pulse_outputs[1];

    if (apu->triangle.enabled &&
        apu->triangle.length_counter > 0 &&
        apu->triangle.linear_counter > 0) {

        triangle =
            (float)triangle_table[apu->triangle.sequence];
    }

    if (apu->noise.enabled &&
        apu->noise.length_counter > 0 &&
        !(apu->noise.shift_register & 1)) {

        uint8_t volume =
            apu->noise.envelope_constant
            ? apu->noise.envelope_volume
            : apu->noise.envelope_decay;

        noise = (float)volume;
    }

    if (apu->dmc.enabled) {
        dmc = (float)apu->dmc.output_level;
    }

    /*
     * Mistura aproximada dos canais do NES.
     * Os valores são mantidos nas escalas originais
     * esperadas pelas fórmulas de mistura.
     */

    float pulse_sum = pulse1 + pulse2;
    float pulse_output = 0.0f;

    if (pulse_sum > 0.0f) {
        pulse_output =
            95.88f /
            ((8128.0f / pulse_sum) + 100.0f);
    }

    float tnd_sum =
        triangle / 8227.0f +
        noise / 12241.0f +
        dmc / 22638.0f;

    float tnd_output = 0.0f;

    if (tnd_sum > 0.0f) {
        tnd_output =
            159.79f /
            ((1.0f / tnd_sum) + 100.0f);
    }

    float output = pulse_output + tnd_output;

    if (output > 1.0f) {
        output = 1.0f;
    }

    return output;
}

/* ============================================================
   CLOCK PRINCIPAL
   ============================================================ */

void apu_clock(APU *apu) {
    if (!apu) {
        return;
    }

    apu->cpu_cycles++;

    if (apu->even_cycle) {
        apu_clock_timer(apu);
    }

    apu->even_cycle = !apu->even_cycle;

    apu_clock_frame(apu);

    /*
     * Gera uma amostra na frequência de 44.100 Hz,
     * sincronizada com os ciclos reais da CPU.
     */
    apu->sample_accumulator += APU_SAMPLE_RATE;

    if (apu->sample_accumulator >=
        (uint32_t)APU_CPU_FREQUENCY) {

        apu->sample_accumulator -=
            (uint32_t)APU_CPU_FREQUENCY;

        apu_generate_one_sample(apu);
    }
}

/* ============================================================
   INICIALIZAÇÃO
   ============================================================ */

void apu_init(APU *apu) {
    if (!apu) {
        return;
    }

    memset(apu, 0, sizeof(APU));

    apu->noise.shift_register = 1;

    apu->dmc.bits_remaining = 8;
    apu->dmc.output_level = 64;
    apu->dmc.timer_period = dmc_period_table[0];

    apu->sample_accumulator = 0;
    apu->even_cycle = false;

    apu->audio_read_position = 0;
    apu->audio_write_position = 0;
    apu->audio_sample_count = 0;
}

/* ============================================================
   RESET
   ============================================================ */

void apu_reset(APU *apu) {
    apu_init(apu);
}

/* ============================================================
   ESCRITA NOS REGISTRADORES
   ============================================================ */

void apu_write(
    APU *apu,
    uint16_t address,
    uint8_t value
) {
    if (!apu || address < 0x4000 || address > 0x4017) {
        return;
    }

    apu->registers[address - 0x4000] = value;

    switch (address) {

        /* PULSE 1 */

        case 0x4000:
        case 0x4004: {
            APU_Pulse *p =
                address == 0x4000
                ? &apu->pulse1
                : &apu->pulse2;

            p->duty = value >> 6;

            p->envelope_loop = (value & 0x20) != 0;
            p->envelope_constant = (value & 0x10) != 0;
            p->envelope_volume = value & 0x0F;

            break;
        }

        case 0x4001:
        case 0x4005: {
            APU_Pulse *p =
                address == 0x4001
                ? &apu->pulse1
                : &apu->pulse2;

            p->sweep_enabled = (value & 0x80) != 0;
            p->sweep_period = (value >> 4) & 7;
            p->sweep_negate = (value & 8) != 0;
            p->sweep_shift = value & 7;
            p->sweep_reload = true;

            break;
        }

        case 0x4002:
        case 0x4006: {
            APU_Pulse *p =
                address == 0x4002
                ? &apu->pulse1
                : &apu->pulse2;

            p->timer_period =
                (p->timer_period & 0x700) | value;

            break;
        }

        case 0x4003:
        case 0x4007: {
            APU_Pulse *p =
                address == 0x4003
                ? &apu->pulse1
                : &apu->pulse2;

            p->timer_period =
                (p->timer_period & 0xFF) |
                ((value & 7) << 8);

            p->sequence = 0;

            p->length_counter =
                length_table[value >> 3];

            p->envelope_start = true;

            break;
        }

        /* TRIANGLE */

        case 0x4008:
            apu->triangle.control_flag = (value & 0x80) != 0;

            apu->triangle.linear_reload_value =
                value & 0x7F;

            break;

        case 0x400A:
            apu->triangle.timer_period =
                (apu->triangle.timer_period & 0x700) |
                value;

            break;

        case 0x400B:
            apu->triangle.timer_period =
                (apu->triangle.timer_period & 0xFF) |
                ((value & 7) << 8);

            apu->triangle.length_counter =
                length_table[value >> 3];

            apu->triangle.linear_reload = true;

            break;

        /* NOISE */

        case 0x400C:
            apu->noise.envelope_loop = (value & 0x20) != 0;
            apu->noise.envelope_constant = (value & 0x10) != 0;
            apu->noise.envelope_volume = value & 0x0F;

            break;

        case 0x400E:
            apu->noise.mode = (value & 0x80) != 0;

            apu->noise.timer_period =
                noise_period_table[value & 0x0F];

            break;

        case 0x400F:
            apu->noise.length_counter =
                length_table[value >> 3];

            apu->noise.envelope_start = true;

            break;

        /* DMC */

        case 0x4010:
            apu->dmc.irq_enabled = (value & 0x80) != 0;
            apu->dmc.loop = (value & 0x40) != 0;

            apu->dmc.timer_period =
                dmc_period_table[value & 0x0F];

            if (!apu->dmc.irq_enabled) {
                apu->dmc.irq_pending = false;
            }

            break;

        case 0x4011:
            apu->dmc.output_level = value & 0x7F;

            break;

        case 0x4012:
            apu->dmc.sample_address =
                0xC000 + ((uint16_t)value << 6);

            break;

        case 0x4013:
            apu->dmc.sample_length =
                ((uint16_t)value << 4) + 1;

            break;

        /* STATUS */

        case 0x4015:
            apu->pulse1.enabled = (value & 1) != 0;
            apu->pulse2.enabled = (value & 2) != 0;
            apu->triangle.enabled = (value & 4) != 0;
            apu->noise.enabled = (value & 8) != 0;
            apu->dmc.enabled = (value & 0x10) != 0;

            if (!apu->pulse1.enabled) {
                apu->pulse1.length_counter = 0;
            }

            if (!apu->pulse2.enabled) {
                apu->pulse2.length_counter = 0;
            }

            if (!apu->triangle.enabled) {
                apu->triangle.length_counter = 0;
            }

            if (!apu->noise.enabled) {
                apu->noise.length_counter = 0;
            }

            if (!apu->dmc.enabled) {
                apu->dmc.bytes_remaining = 0;
            } else if (apu->dmc.bytes_remaining == 0) {
                apu->dmc.current_address =
                    apu->dmc.sample_address;

                apu->dmc.bytes_remaining =
                    apu->dmc.sample_length;
            }

            break;

        case 0x4017:
            apu->five_step_mode = (value & 0x80) != 0;
            apu->frame_irq_inhibit = (value & 0x40) != 0;

            if (apu->frame_irq_inhibit) {
                apu->frame_irq = false;
            }

            apu->frame_counter = 0;

            break;

        default:
            break;
    }
}

/* ============================================================
   LEITURA DOS REGISTRADORES
   ============================================================ */

uint8_t apu_read(APU *apu, uint16_t address) {
    if (!apu || address != 0x4015) {
        return 0;
    }

    uint8_t status = 0;

    if (apu->pulse1.length_counter > 0) {
        status |= 0x01;
    }

    if (apu->pulse2.length_counter > 0) {
        status |= 0x02;
    }

    if (apu->triangle.length_counter > 0) {
        status |= 0x04;
    }

    if (apu->noise.length_counter > 0) {
        status |= 0x08;
    }

    if (apu->dmc.bytes_remaining > 0) {
        status |= 0x10;
    }

    if (apu->frame_irq) {
        status |= 0x40;
    }

    if (apu->dmc.irq_pending) {
        status |= 0x80;
    }

    apu->frame_irq = false;

    return status;
}

/* ============================================================
   DMC - ENTRADA DE AMOSTRA
   ============================================================ */

void apu_set_dmc_sample(APU *apu, uint8_t value) {
    if (!apu) {
        return;
    }

    apu->dmc.sample_buffer = value;
}

/* ============================================================
   LEITURA DO BUFFER DE AUDIO
   ============================================================ */

size_t apu_read_samples(
    APU *apu,
    int16_t *buffer,
    size_t sample_count
) {
    if (!apu || !buffer || sample_count == 0) {
        return 0;
    }

    size_t samples_read = 0;

    while (samples_read < sample_count &&
           apu->audio_sample_count > 0) {

        buffer[samples_read] =
            apu->audio_buffer[apu->audio_read_position];

        apu->audio_read_position =
            (apu->audio_read_position + 1) % APU_BUFFER_SIZE;

        apu->audio_sample_count--;
        samples_read++;
    }

    return samples_read;
}

/* ============================================================
   COMPATIBILIDADE COM A FUNCAO ANTIGA
   ============================================================ */

size_t apu_generate_samples(
    APU *apu,
    int16_t *buffer,
    size_t sample_count
) {
    /*
     * Não avança o relógio da APU.
     * Apenas retira amostras que já foram produzidas.
     */
    return apu_read_samples(apu, buffer, sample_count);
}
