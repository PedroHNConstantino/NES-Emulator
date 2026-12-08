
#include "nes.h"
#include "graphics.h"
#include "apu.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>

#define FRAME_RATE 60.0
#define ROM_PATH_SIZE 4096
#define ERROR_SIZE 256
#define AUDIO_SAMPLES_PER_FRAME 1024

/*
 * Verifica se o arquivo selecionado e um ZIP.
 */
static bool is_zip_file(const char *path) {
    if (path == NULL) {
        return false;
    }

    const char *extension = strrchr(path, '.');

    if (extension == NULL || strlen(extension) != 4) {
        return false;
    }

    return (
        tolower((unsigned char)extension[1]) == 'z' &&
        tolower((unsigned char)extension[2]) == 'i' &&
        tolower((unsigned char)extension[3]) == 'p'
    );
}

/*
 * Atualiza a barra de status da interface.
 */
static void update_status(
    Graphics *graphics,
    const char *rom_path,
    bool rom_loaded,
    bool paused,
    unsigned speed
) {
    const char *rom_name = rom_loaded
        ? rom_path
        : "Nenhuma ROM carregada";

    const char *status;

    if (!rom_loaded) {
        status = "Aguardando ROM";
    } else if (paused) {
        status = "Emulacao pausada";
    } else {
        status = "Emulacao iniciada";
    }

    graphics_set_status(
        graphics,
        rom_name,
        status,
        speed
    );
}

/*
 * Retira as amostras da APU e envia para o dispositivo SDL.
 *
 * A APU gera as amostras durante nes_step().
 * Esta funcao apenas consome o buffer e envia o audio.
 */
static void update_audio(Nes *nes, Graphics *graphics) {
    int16_t samples[AUDIO_SAMPLES_PER_FRAME];

    size_t sample_count = apu_read_samples(
        &nes->bus.apu,
        samples,
        AUDIO_SAMPLES_PER_FRAME
    );

    if (sample_count == 0) {
        return;
    }

    if (graphics_audio_available(graphics)) {
        graphics_audio_queue(
            graphics,
            samples,
            sample_count
        );
    }
}

/*
 * Abre o seletor de arquivos e carrega a ROM selecionada.
 *
 * Retorno:
 *  1 = ROM carregada
 *  0 = cancelamento ou erro
 */
static int load_selected_rom(
    Nes *nes,
    Graphics *graphics,
    char *rom_path,
    size_t path_size,
    unsigned speed
) {
    char error[ERROR_SIZE] = {0};

    int selection = graphics_select_rom(
        rom_path,
        path_size
    );

    if (selection == 1) {
        printf("[ROM] Selecao cancelada.\n");
        return 0;
    }

    if (selection < 0) {
        fprintf(
            stderr,
            "[ROM] Erro ao abrir o seletor de arquivos.\n"
        );

        return 0;
    }

    if (is_zip_file(rom_path)) {
        printf("[ROM] Arquivo ZIP selecionado: %s\n", rom_path);
        printf("[ROM] Procurando arquivo NES dentro do ZIP...\n");
    } else {
        printf("[ROM] Arquivo selecionado: %s\n", rom_path);
    }

    if (nes_load_rom(
        nes,
        rom_path,
        error,
        sizeof(error)
    ) != 0) {
        fprintf(
            stderr,
            "[ROM] Falha no carregamento: %s\n",
            error
        );

        graphics_set_status(
            graphics,
            "Erro ao carregar ROM",
            error,
            speed
        );

        return 0;
    }

    if (is_zip_file(rom_path)) {
        printf("[ROM] ROM extraida e carregada com sucesso!\n");
    } else {
        printf("[ROM] ROM carregada com sucesso!\n");
    }

    return 1;
}

/*
 * Imprime informacoes detalhadas da CPU e da PPU.
 *
 * Esta funcao sera chamada somente quando a CPU entrar em JAM.
 */
static void print_ppu_debug(const Nes *nes) {
    printf("\n========== DIAGNOSTICO NES ==========\n");

    printf(
        "[CPU] PC: $%04X | Ciclos: %llu | JAM: %d\n",
        nes->cpu.pc,
        (unsigned long long)nes->cpu.cycles,
        nes->cpu.jammed
    );

    printf(
        "[PPU] Quadro: %llu | Scanline: %u | Dot: %u\n",
        (unsigned long long)nes->ppu.frame,
        nes->ppu.scanline,
        nes->ppu.dot
    );

    printf(
        "[PPU] CTRL: $%02X | MASK: $%02X | STATUS: $%02X\n",
        nes->ppu.control,
        nes->ppu.mask,
        nes->ppu.status
    );

    printf(
        "[PPU] CHR: %zu bytes | Cartucho conectado: %s\n",
        nes->cartridge.chr_memory_size,
        nes->ppu.cartridge != NULL ? "sim" : "nao"
    );

    printf(
        "[PPU] Name Table: %02X %02X %02X %02X\n",
        ppu_memory_read((PPU *)&nes->ppu, 0x2000),
        ppu_memory_read((PPU *)&nes->ppu, 0x2001),
        ppu_memory_read((PPU *)&nes->ppu, 0x2002),
        ppu_memory_read((PPU *)&nes->ppu, 0x2003)
    );

    printf(
        "[PPU] Paleta: %02X %02X %02X %02X\n",
        ppu_memory_read((PPU *)&nes->ppu, 0x3F00),
        ppu_memory_read((PPU *)&nes->ppu, 0x3F01),
        ppu_memory_read((PPU *)&nes->ppu, 0x3F02),
        ppu_memory_read((PPU *)&nes->ppu, 0x3F03)
    );

    printf("=====================================\n\n");
}

/*
 * Transfere os estados do teclado para os controles virtuais.
 */
static void update_nes_controllers(
    Nes *nes,
    const Graphics *graphics
) {
    for (unsigned port = 0; port < 2; port++) {
        uint8_t state =
            graphics_get_controller_state(graphics, port);

        for (unsigned button = 0;
             button < CONTROLLER_BUTTON_COUNT;
             button++) {

            bool pressed = (state & (1u << button)) != 0;

            controller_set_button(
                &nes->bus.controllers[port],
                (ControllerButton)button,
                pressed
            );
        }
    }
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    Nes nes;
    Graphics graphics;

    bool rom_loaded = false;
    bool paused = true;
    bool running = true;

    char rom_path[ROM_PATH_SIZE] = {0};

    unsigned speed_multiplier = 1;

    /*
     * Inicializacao do NES.
     */
    nes_init(&nes);

    /*
     * Inicializacao da interface grafica.
     */
    if (graphics_init(&graphics) != 0) {
        fprintf(
            stderr,
            "Falha ao inicializar a interface grafica.\n"
        );

        nes_free(&nes);
        return EXIT_FAILURE;
    }

    printf("NES Emulator iniciado.\n");
    printf("Selecione Arquivo > Abrir ROM para comecar.\n");

    update_status(
        &graphics,
        rom_path,
        rom_loaded,
        paused,
        speed_multiplier
    );

    /*
     * Loop principal da aplicacao.
     */
    while (running && graphics.running) {

        /*
         * Processamento dos eventos da interface.
         */
        GraphicsAction action =
            graphics_handle_events(&graphics);

        update_nes_controllers(&nes, &graphics);

        switch (action) {

            /*
             * ABRIR ROM
             */
            case GRAPHICS_ACTION_OPEN_ROM:

                if (load_selected_rom(
                    &nes,
                    &graphics,
                    rom_path,
                    sizeof(rom_path),
                    speed_multiplier
                )) {
                    graphics_audio_clear(&graphics);

                    rom_loaded = true;
                    paused = false;

                    update_status(
                        &graphics,
                        rom_path,
                        rom_loaded,
                        paused,
                        speed_multiplier
                    );

                    printf("[EMULACAO] Iniciada.\n");
                }

                break;

            /*
             * FECHAR ROM
             */
            case GRAPHICS_ACTION_CLOSE_ROM:

                if (rom_loaded) {
                    graphics_audio_clear(&graphics);

                    nes_free(&nes);
                    nes_init(&nes);

                    rom_loaded = false;
                    paused = true;

                    memset(
                        rom_path,
                        0,
                        sizeof(rom_path)
                    );

                    memset(
                        graphics.framebuffer,
                        0,
                        sizeof(graphics.framebuffer)
                    );

                    graphics_update_framebuffer(
                        &graphics,
                        graphics.framebuffer
                    );

                    update_status(
                        &graphics,
                        rom_path,
                        rom_loaded,
                        paused,
                        speed_multiplier
                    );

                    printf("[ROM] ROM fechada.\n");
                }

                break;

            /*
             * PAUSAR / CONTINUAR
             */
            case GRAPHICS_ACTION_TOGGLE_PAUSE:

                if (rom_loaded) {
                    paused = !paused;

                    update_status(
                        &graphics,
                        rom_path,
                        rom_loaded,
                        paused,
                        speed_multiplier
                    );

                    printf(
                        paused
                            ? "[EMULACAO] Pausada.\n"
                            : "[EMULACAO] Iniciada.\n"
                    );
                }

                break;

            /*
             * REINICIAR EMULACAO
             */
            case GRAPHICS_ACTION_RESET:

                if (rom_loaded) {
                    graphics_audio_clear(&graphics);

                    nes_free(&nes);
                    nes_init(&nes);

                    char error[ERROR_SIZE] = {0};

                    if (nes_load_rom(
                        &nes,
                        rom_path,
                        error,
                        sizeof(error)
                    ) == 0) {
                        paused = false;

                        memset(
                            graphics.framebuffer,
                            0,
                            sizeof(graphics.framebuffer)
                        );

                        graphics_update_framebuffer(
                            &graphics,
                            graphics.framebuffer
                        );

                        printf("[EMULACAO] Reiniciada.\n");
                    } else {
                        rom_loaded = false;
                        paused = true;

                        fprintf(
                            stderr,
                            "[ROM] Erro ao reiniciar: %s\n",
                            error
                        );
                    }

                    update_status(
                        &graphics,
                        rom_path,
                        rom_loaded,
                        paused,
                        speed_multiplier
                    );
                }

                break;

            /*
             * VELOCIDADE 1X
             */
            case GRAPHICS_ACTION_SPEED_1X:

                speed_multiplier = 1;

                update_status(
                    &graphics,
                    rom_path,
                    rom_loaded,
                    paused,
                    speed_multiplier
                );

                printf("[EMULACAO] Velocidade: 1x\n");

                break;

            /*
             * VELOCIDADE 2X
             */
            case GRAPHICS_ACTION_SPEED_2X:

                speed_multiplier = 2;

                update_status(
                    &graphics,
                    rom_path,
                    rom_loaded,
                    paused,
                    speed_multiplier
                );

                printf("[EMULACAO] Velocidade: 2x\n");

                break;

            /*
             * CONFIGURACOES DOS CONTROLES
             */
            case GRAPHICS_ACTION_CONTROLS:

                graphics_show_controls_dialog(&graphics);

                break;

            /*
             * SOBRE O PROJETO
             */
            case GRAPHICS_ACTION_ABOUT:

                SDL_ShowSimpleMessageBox(
                    SDL_MESSAGEBOX_INFORMATION,
                    "Sobre o NES Emulator",
                    "Emulador de Nintendo Entertainment System\n"
                    "GITHUB: https://github.com/PedroHNConstantinos",
                    graphics.window
                );

                break;

            /*
             * SAIR
             */
            case GRAPHICS_ACTION_EXIT:

                running = false;

                break;

            case GRAPHICS_ACTION_NONE:
            default:

                break;
        }

        if (!running || !graphics.running) {
            break;
        }

        /*
         * EXECUCAO DA EMULACAO
         */
        if (rom_loaded && !paused && !nes.cpu.jammed) {

            Uint64 frame_start =
                SDL_GetPerformanceCounter();

            uint64_t previous_frame = nes.ppu.frame;

            /*
             * Executa a CPU ate a PPU completar um quadro.
             */
            while (
                nes.ppu.frame == previous_frame &&
                !nes.cpu.jammed
            ) {
                nes_step(&nes);
            }

            /*
             * Atualiza o audio depois da execucao do quadro.
             */
            update_audio(&nes, &graphics);

            /*
             * Diagnostico periodico.
             */
            if (nes.ppu.frame != previous_frame) {
                static uint64_t debug_frames = 0;

                debug_frames++;

                if (debug_frames % 60 == 0) {
                    fprintf(
                        stderr,
                        "\n[DEBUG] Frame: %llu | PC: $%04X | CPU ciclos: %llu\n"
                        "PPU: Scanline %d | Dot %d | JAM: %d\n",
                        (unsigned long long)nes.ppu.frame,
                        nes.cpu.pc,
                        (unsigned long long)nes.cpu.cycles,
                        nes.ppu.scanline,
                        nes.ppu.dot,
                        nes.cpu.jammed
                    );
                }
            }

            if (
                nes.ppu.frame != previous_frame ||
                nes.cpu.jammed
            ) {
                ppu_render_frame(&nes.ppu);

                graphics_update_framebuffer(
                    &graphics,
                    nes.ppu.framebuffer
                );
            }

            /*
             * Diagnostico somente quando a CPU trava.
             */
            if (nes.cpu.jammed) {

                print_ppu_debug(&nes);

                paused = true;

                update_status(
                    &graphics,
                    rom_path,
                    rom_loaded,
                    paused,
                    speed_multiplier
                );

                printf("[CPU] Entrou em estado JAM.\n");

                printf(
                    "[CPU] PC final: $%04X\n",
                    nes.cpu.pc
                );
            }

            /*
             * Apresenta o quadro na janela.
             */
            graphics_present(&graphics);

            /*
             * Limitador de FPS.
             */
            Uint64 frame_end =
                SDL_GetPerformanceCounter();

            double elapsed_ms =
                (double)(frame_end - frame_start) *
                1000.0 /
                (double)SDL_GetPerformanceFrequency();

            double target_ms =
                1000.0 /
                (FRAME_RATE * speed_multiplier);

            if (elapsed_ms < target_ms) {
                SDL_Delay(
                    (Uint32)(target_ms - elapsed_ms)
                );
            }

        } else {

            /*
             * Mantem a interface funcionando quando:
             * - nenhuma ROM esta carregada;
             * - a emulacao esta pausada;
             * - a CPU entrou em JAM.
             */
            graphics_present(&graphics);
            SDL_Delay(10);
        }
    }

    /*
     * Encerramento e liberacao de recursos.
     */
    printf("Encerrando NES Emulator...\n");

    graphics_free(&graphics);
    nes_free(&nes);

    return EXIT_SUCCESS;
}
