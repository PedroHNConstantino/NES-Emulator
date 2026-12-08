
#ifndef NES_APU_H
#define NES_APU_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define APU_SAMPLE_RATE 44100
#define APU_CPU_FREQUENCY 1789773.0
#define APU_FRAME_COUNTER_RATE 240

#define APU_BUFFER_SIZE 2048

typedef struct {
    uint8_t duty;
    uint8_t sequence;
    uint8_t length_counter;
    uint8_t envelope_volume;
    uint8_t envelope_decay;
    uint8_t envelope_divider;
    bool envelope_start;
    bool envelope_loop;
    bool envelope_constant;
    bool enabled;
    uint16_t timer;
    uint16_t timer_period;
    bool sweep_enabled;
    bool sweep_negate;
    bool sweep_reload;
    uint8_t sweep_period;
    uint8_t sweep_shift;
    uint8_t sweep_divider;
} APU_Pulse;

typedef struct {
    uint8_t sequence;
    uint8_t length_counter;
    uint16_t timer;
    uint16_t timer_period;
    bool enabled;
    bool linear_reload;
    bool control_flag;
    uint8_t linear_counter;
    uint8_t linear_reload_value;
} APU_Triangle;

typedef struct {
    uint16_t timer;
    uint16_t timer_period;
    uint16_t shift_register;
    uint8_t length_counter;
    uint8_t envelope_volume;
    uint8_t envelope_decay;
    uint8_t envelope_divider;
    bool envelope_start;
    bool envelope_loop;
    bool envelope_constant;
    bool mode;
    bool enabled;
} APU_Noise;

typedef struct {
    uint16_t timer;
    uint16_t timer_period;
    uint16_t sample_address;
    uint16_t current_address;
    uint16_t sample_length;
    uint16_t bytes_remaining;
    uint8_t sample_buffer;
    uint8_t shift_register;
    uint8_t bits_remaining;
    uint8_t output_level;
    bool enabled;
    bool loop;
    bool irq_enabled;
    bool silence;
    bool irq_pending;
} APU_DMC;

typedef struct {
    APU_Pulse pulse1;
    APU_Pulse pulse2;
    APU_Triangle triangle;
    APU_Noise noise;
    APU_DMC dmc;

    uint8_t registers[0x18];

    uint32_t cpu_cycles;
    uint32_t sample_accumulator;
    uint32_t frame_counter;

    uint8_t frame_step;

    bool five_step_mode;
    bool frame_irq_inhibit;
    bool frame_irq;
    bool even_cycle;

    float sample;

    /* Buffer circular de áudio PCM */
    int16_t audio_buffer[APU_BUFFER_SIZE];
    size_t audio_read_position;
    size_t audio_write_position;
    size_t audio_sample_count;

} APU;

void apu_init(APU *apu);
void apu_reset(APU *apu);

void apu_write(APU *apu, uint16_t address, uint8_t value);
uint8_t apu_read(APU *apu, uint16_t address);

void apu_clock(APU *apu);
void apu_clock_frame(APU *apu);
void apu_clock_timer(APU *apu);

float apu_mix_output(const APU *apu);

/* Retira amostras já produzidas pela APU. */
size_t apu_read_samples(
    APU *apu,
    int16_t *buffer,
    size_t sample_count
);

/* Mantida por compatibilidade: agora lê o buffer, não avança a APU. */
size_t apu_generate_samples(
    APU *apu,
    int16_t *buffer,
    size_t sample_count
);

void apu_set_dmc_sample(APU *apu, uint8_t value);

#endif
