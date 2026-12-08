#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "graphics.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <windows.h>
#include <commdlg.h>

/* ============================================================
 * CONSTANTES
 * ============================================================ */

#define WINDOW_WIDTH \
    (NES_SCREEN_WIDTH * NES_WINDOW_SCALE)

#define WINDOW_HEIGHT \
    (NES_SCREEN_HEIGHT * NES_WINDOW_SCALE + \
     NES_MENU_HEIGHT + NES_STATUS_HEIGHT)

#define MENU_COUNT 4
#define MENU_ITEM_HEIGHT 28

#define GAMEPAD_AXIS_DEADZONE 12000
#define GAMEPAD_AXIS_CAPTURE_THRESHOLD 16000

#define CONTROLS_WINDOW_WIDTH 820
#define CONTROLS_WINDOW_HEIGHT 500

/* ============================================================
 * DECLARAÇÕES INTERNAS
 * ============================================================ */

typedef struct {
    const char *name;
    int x;
    int width;
    const char **items;
    int item_count;
} Menu;

static void open_gamepad(Graphics *graphics, int device_index);

static int find_gamepad_port(
    const Graphics *graphics,
    SDL_JoystickID instance_id
);

static void close_gamepad(
    Graphics *graphics,
    SDL_JoystickID instance_id
);

static void handle_gamepad_button(
    Graphics *graphics,
    const SDL_ControllerButtonEvent *event,
    bool pressed
);


static void update_controller_key(
    Graphics *graphics,
    SDL_Scancode key,
    bool pressed
);

static void capture_keyboard_key(
    Graphics *graphics,
    SDL_Scancode key
);

static bool is_trigger_axis(SDL_GameControllerAxis axis);

static const char *get_axis_name(SDL_GameControllerAxis axis);

/* ============================================================
 * MENUS
 * ============================================================ */

static const char *file_items[] = {
    "Abrir ROM...",
    "Fechar ROM",
    "Sair"
};

static const char *emulation_items[] = {
    "Iniciar / Pausar",
    "Reiniciar",
    "Velocidade 1x",
    "Velocidade 2x"
};

static const char *settings_items[] = {
    "Configurar controles..."
};

static const char *help_items[] = {
    "Sobre o emulador"
};

static Menu menus[MENU_COUNT] = {
    {"Arquivo", 0, 85, file_items, 3},
    {"Emulação", 85, 105, emulation_items, 4},
    {"Configurações", 190, 130, settings_items, 1},
    {"Ajuda", 320, 75, help_items, 1}
};

/* ============================================================
 * FUNÇÕES GRÁFICAS
 * ============================================================ */

static void draw_rect(
    Graphics *graphics,
    int x,
    int y,
    int width,
    int height,
    SDL_Color color
) {
    SDL_Rect rect = {x, y, width, height};

    SDL_SetRenderDrawColor(
        graphics->renderer,
        color.r,
        color.g,
        color.b,
        color.a
    );

    SDL_RenderFillRect(graphics->renderer, &rect);
}

static void draw_text(
    Graphics *graphics,
    const char *text,
    int x,
    int y,
    SDL_Color color
) {
    if (graphics->font == NULL || text == NULL) {
        return;
    }

    SDL_Surface *surface = TTF_RenderUTF8_Blended(
        graphics->font,
        text,
        color
    );

    if (surface == NULL) {
        return;
    }

    SDL_Texture *texture = SDL_CreateTextureFromSurface(
        graphics->renderer,
        surface
    );

    if (texture != NULL) {
        SDL_Rect destination = {
            x,
            y,
            surface->w,
            surface->h
        };

        SDL_RenderCopy(
            graphics->renderer,
            texture,
            NULL,
            &destination
        );

        SDL_DestroyTexture(texture);
    }

    SDL_FreeSurface(surface);
}

static void draw_menu_bar(Graphics *graphics) {
    SDL_Color background = {220, 220, 220, 255};
    SDL_Color text_color = {25, 25, 25, 255};
    SDL_Color selected_color = {185, 205, 230, 255};

    draw_rect(
        graphics,
        0,
        0,
        WINDOW_WIDTH,
        NES_MENU_HEIGHT,
        background
    );

    for (int i = 0; i < MENU_COUNT; i++) {
        if (graphics->active_menu == i) {
            draw_rect(
                graphics,
                menus[i].x,
                0,
                menus[i].width,
                NES_MENU_HEIGHT,
                selected_color
            );
        }

        draw_text(
            graphics,
            menus[i].name,
            menus[i].x + 10,
            7,
            text_color
        );
    }

    SDL_Color separator = {150, 150, 150, 255};

    draw_rect(
        graphics,
        0,
        NES_MENU_HEIGHT - 1,
        WINDOW_WIDTH,
        1,
        separator
    );
}

static void draw_dropdown(Graphics *graphics) {
    if (graphics->active_menu < 0 ||
        graphics->active_menu >= MENU_COUNT) {
        return;
    }

    Menu *menu = &menus[graphics->active_menu];

    int dropdown_height =
        menu->item_count * MENU_ITEM_HEIGHT;

    SDL_Color background = {245, 245, 245, 255};
    SDL_Color border = {100, 100, 100, 255};
    SDL_Color text_color = {25, 25, 25, 255};

    draw_rect(
        graphics,
        menu->x,
        NES_MENU_HEIGHT,
        menu->width + 75,
        dropdown_height,
        background
    );

    draw_rect(
        graphics,
        menu->x,
        NES_MENU_HEIGHT,
        menu->width + 75,
        1,
        border
    );

    for (int i = 0; i < menu->item_count; i++) {
        int y = NES_MENU_HEIGHT + i * MENU_ITEM_HEIGHT;

        draw_text(
            graphics,
            menu->items[i],
            menu->x + 12,
            y + 6,
            text_color
        );

        draw_rect(
            graphics,
            menu->x,
            y + MENU_ITEM_HEIGHT - 1,
            menu->width + 75,
            1,
            border
        );
    }
}

static void draw_status_bar(Graphics *graphics) {
    SDL_Color background = {220, 220, 220, 255};
    SDL_Color text_color = {35, 35, 35, 255};

    int y = NES_MENU_HEIGHT +
            NES_SCREEN_HEIGHT * NES_WINDOW_SCALE;

    draw_rect(
        graphics,
        0,
        y,
        WINDOW_WIDTH,
        NES_STATUS_HEIGHT,
        background
    );

    draw_text(
        graphics,
        graphics->rom_name,
        8,
        y + 5,
        text_color
    );

    char right_text[160];

    snprintf(
        right_text,
        sizeof(right_text),
        "%s | Velocidade: %ux",
        graphics->status_text,
        graphics->speed_multiplier
    );

    draw_text(
        graphics,
        right_text,
        450,
        y + 5,
        text_color
    );
}

static void draw_game_area(Graphics *graphics) {
    SDL_Rect destination = {
        0,
        NES_MENU_HEIGHT,
        WINDOW_WIDTH,
        NES_SCREEN_HEIGHT * NES_WINDOW_SCALE
    };

    SDL_UpdateTexture(
        graphics->texture,
        NULL,
        graphics->framebuffer,
        NES_SCREEN_WIDTH * sizeof(uint32_t)
    );

    SDL_RenderCopy(
        graphics->renderer,
        graphics->texture,
        NULL,
        &destination
    );
}

/* ============================================================
 * CAMINHO DAS CONFIGURAÇÕES
 * ============================================================ */

/*
 * Abre um arquivo cujo caminho esta em UTF-8.
 *
 * O CRT do Windows usa caminhos UTF-16 nas funcoes wide-character.
 * Esta funcao permite manter a API compartilhada em UTF-8.
 */
static FILE *open_utf8_file(const char *path, const wchar_t *mode) {
    if (path == NULL || mode == NULL) {
        return NULL;
    }

    int wide_length = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        path,
        -1,
        NULL,
        0
    );

    if (wide_length <= 0) {
        return NULL;
    }

    wchar_t *wide_path = malloc(
        (size_t)wide_length * sizeof(wchar_t)
    );

    if (wide_path == NULL) {
        return NULL;
    }

    if (MultiByteToWideChar(
            CP_UTF8,
            MB_ERR_INVALID_CHARS,
            path,
            -1,
            wide_path,
            wide_length
        ) == 0) {
        free(wide_path);
        return NULL;
    }

    FILE *file = _wfopen(wide_path, mode);
    free(wide_path);

    return file;
}

/*
 * SDL_GetPrefPath cria e retorna o diretorio de preferencias do aplicativo.
 * O caminho retornado pelo SDL termina com o separador apropriado.
 */
static bool get_controls_path(char *path, size_t size) {
    if (path == NULL || size == 0 || size > INT_MAX) {
        return false;
    }

    path[0] = '\0';

    char *preferences_path = SDL_GetPrefPath(
        "PedroHNConstantinos",
        "NES_Emulator"
    );

    if (preferences_path == NULL) {
        fprintf(
            stderr,
            "[CONTROLS] Nao foi possivel obter a pasta de preferencias: %s\n",
            SDL_GetError()
        );
        return false;
    }

    int result = snprintf(
        path,
        size,
        "%scontrols.cfg",
        preferences_path
    );

    SDL_free(preferences_path);

    return result >= 0 && (size_t)result < size;
}

/* ============================================================
 * AUXILIARES DOS EIXOS
 * ============================================================ */

static bool is_trigger_axis(SDL_GameControllerAxis axis) {
    return axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ||
           axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
}

static const char *get_axis_name(SDL_GameControllerAxis axis) {
    switch (axis) {
        case SDL_CONTROLLER_AXIS_LEFTX:
            return "LSTICK_X";

        case SDL_CONTROLLER_AXIS_LEFTY:
            return "LSTICK_Y";

        case SDL_CONTROLLER_AXIS_RIGHTX:
            return "RSTICK_X";

        case SDL_CONTROLLER_AXIS_RIGHTY:
            return "RSTICK_Y";

        case SDL_CONTROLLER_AXIS_TRIGGERLEFT:
            return "LT";

        case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:
            return "RT";

        default:
            return "EIXO";
    }
}

/* ============================================================
 * PADRÕES DOS CONTROLES
 * ============================================================ */

void graphics_restore_default_controls(Graphics *graphics) {
    if (graphics == NULL) {
        return;
    }

    graphics->capturing_input = false;

    for (unsigned port = 0; port < 2; port++) {
        graphics->input_devices[port] =
            INPUT_DEVICE_KEYBOARD;

        graphics->controller_states[port] = 0;
        graphics->gamepad_states[port] = 0;
        graphics->gamepad_axis_states[port] = 0;

        memset(
            graphics->gamepad_axis_values[port],
            0,
            sizeof(graphics->gamepad_axis_values[port])
        );

        for (unsigned button = 0;
             button < CONTROLLER_BUTTON_COUNT;
             button++) {

            graphics->controller_keys[port][button] =
                SDL_SCANCODE_UNKNOWN;

            graphics->gamepad_buttons[port][button] =
                SDL_CONTROLLER_BUTTON_INVALID;

            graphics->gamepad_axis_bindings[port][button].axis =
                SDL_CONTROLLER_AXIS_INVALID;

            graphics->gamepad_axis_bindings[port][button].direction = 0;
        }
    }

    /* Jogador 1: teclado */

    graphics->controller_keys[0][CONTROLLER_A] =
        SDL_SCANCODE_X;

    graphics->controller_keys[0][CONTROLLER_B] =
        SDL_SCANCODE_Z;

    graphics->controller_keys[0][CONTROLLER_SELECT] =
        SDL_SCANCODE_RSHIFT;

    graphics->controller_keys[0][CONTROLLER_START] =
        SDL_SCANCODE_RETURN;

    graphics->controller_keys[0][CONTROLLER_UP] =
        SDL_SCANCODE_UP;

    graphics->controller_keys[0][CONTROLLER_DOWN] =
        SDL_SCANCODE_DOWN;

    graphics->controller_keys[0][CONTROLLER_LEFT] =
        SDL_SCANCODE_LEFT;

    graphics->controller_keys[0][CONTROLLER_RIGHT] =
        SDL_SCANCODE_RIGHT;

    /* Botões digitais padrão */

    for (unsigned port = 0; port < 2; port++) {
        graphics->gamepad_buttons[port][CONTROLLER_A] =
            SDL_CONTROLLER_BUTTON_A;

        graphics->gamepad_buttons[port][CONTROLLER_B] =
            SDL_CONTROLLER_BUTTON_B;

        graphics->gamepad_buttons[port][CONTROLLER_SELECT] =
            SDL_CONTROLLER_BUTTON_BACK;

        graphics->gamepad_buttons[port][CONTROLLER_START] =
            SDL_CONTROLLER_BUTTON_START;

        graphics->gamepad_buttons[port][CONTROLLER_UP] =
            SDL_CONTROLLER_BUTTON_DPAD_UP;

        graphics->gamepad_buttons[port][CONTROLLER_DOWN] =
            SDL_CONTROLLER_BUTTON_DPAD_DOWN;

        graphics->gamepad_buttons[port][CONTROLLER_LEFT] =
            SDL_CONTROLLER_BUTTON_DPAD_LEFT;

        graphics->gamepad_buttons[port][CONTROLLER_RIGHT] =
            SDL_CONTROLLER_BUTTON_DPAD_RIGHT;

        /* Analógico esquerdo padrão */

        graphics->gamepad_axis_bindings[port][CONTROLLER_LEFT].axis =
            SDL_CONTROLLER_AXIS_LEFTX;

        graphics->gamepad_axis_bindings[port][CONTROLLER_LEFT].direction =
            -1;

        graphics->gamepad_axis_bindings[port][CONTROLLER_RIGHT].axis =
            SDL_CONTROLLER_AXIS_LEFTX;

        graphics->gamepad_axis_bindings[port][CONTROLLER_RIGHT].direction =
            1;

        graphics->gamepad_axis_bindings[port][CONTROLLER_UP].axis =
            SDL_CONTROLLER_AXIS_LEFTY;

        graphics->gamepad_axis_bindings[port][CONTROLLER_UP].direction =
            -1;

        graphics->gamepad_axis_bindings[port][CONTROLLER_DOWN].axis =
            SDL_CONTROLLER_AXIS_LEFTY;

        graphics->gamepad_axis_bindings[port][CONTROLLER_DOWN].direction =
            1;
    }
}

/* ============================================================
 * SALVAR CONFIGURAÇÕES
 * ============================================================ */

bool graphics_save_controls(const Graphics *graphics) {
    if (graphics == NULL) {
        return false;
    }

    char path[600];

    if (!get_controls_path(path, sizeof(path))) {
        return false;
    }

    FILE *file = open_utf8_file(path, L"w");

    if (file == NULL) {
        return false;
    }

    for (unsigned port = 0; port < 2; port++) {
        fprintf(
            file,
            "P %u 0 %u\n",
            port,
            (unsigned)graphics->input_devices[port]
        );

        for (unsigned button = 0;
             button < CONTROLLER_BUTTON_COUNT;
             button++) {

            fprintf(
                file,
                "K %u %u %d\n",
                port,
                button,
                (int)graphics->controller_keys[port][button]
            );

            fprintf(
                file,
                "G %u %u %d\n",
                port,
                button,
                (int)graphics->gamepad_buttons[port][button]
            );

            fprintf(
                file,
                "X %u %u %d %d\n",
                port,
                button,
                (int)graphics->gamepad_axis_bindings[port][button].axis,
                (int)graphics->gamepad_axis_bindings[port][button].direction
            );
        }
    }

    bool success = (fclose(file) == 0);

    return success;
}

/* ============================================================
 * CARREGAR CONFIGURAÇÕES
 * ============================================================ */

bool graphics_load_controls(Graphics *graphics) {
    if (graphics == NULL) {
        return false;
    }

    char path[600];

    if (!get_controls_path(path, sizeof(path))) {
        return false;
    }

    FILE *file = open_utf8_file(path, L"r");

    if (file == NULL) {
        return false;
    }

    char line[128];

    while (fgets(line, sizeof(line), file) != NULL) {
        char type;
        unsigned port;
        unsigned button;
        int value;
        int direction;

        if (sscanf(line, " %c", &type) != 1) {
            continue;
        }

        if (type == 'P') {
            if (sscanf(
                    line,
                    " %c %u %*u %d",
                    &type,
                    &port,
                    &value
                ) == 3 &&
                port < 2 &&
                value >= INPUT_DEVICE_KEYBOARD &&
                value <= INPUT_DEVICE_GAMEPAD) {

                graphics->input_devices[port] =
                    (InputDevice)value;
            }
        }

        else if (type == 'K') {
            if (sscanf(
                    line,
                    " %c %u %u %d",
                    &type,
                    &port,
                    &button,
                    &value
                ) == 4 &&
                port < 2 &&
                button < CONTROLLER_BUTTON_COUNT &&
                value >= SDL_SCANCODE_UNKNOWN &&
                value < SDL_NUM_SCANCODES) {

                graphics->controller_keys[port][button] =
                    (SDL_Scancode)value;
            }
        }

        else if (type == 'G') {
            if (sscanf(
                    line,
                    " %c %u %u %d",
                    &type,
                    &port,
                    &button,
                    &value
                ) == 4 &&
                port < 2 &&
                button < CONTROLLER_BUTTON_COUNT &&
                value >= SDL_CONTROLLER_BUTTON_INVALID &&
                value < SDL_CONTROLLER_BUTTON_MAX) {

                graphics->gamepad_buttons[port][button] =
                    (SDL_GameControllerButton)value;
            }
        }

        else if (type == 'X') {
            if (sscanf(
                    line,
                    " %c %u %u %d %d",
                    &type,
                    &port,
                    &button,
                    &value,
                    &direction
                ) == 5 &&
                port < 2 &&
                button < CONTROLLER_BUTTON_COUNT &&
                value >= SDL_CONTROLLER_AXIS_INVALID &&
                value < SDL_CONTROLLER_AXIS_MAX &&
                (direction == -1 ||
                 direction == 0 ||
                 direction == 1)) {

                graphics->gamepad_axis_bindings[port][button].axis =
                    (SDL_GameControllerAxis)value;

                graphics->gamepad_axis_bindings[port][button].direction =
                    (int8_t)direction;
            }
        }
    }

    fclose(file);

    return true;
}

/* ============================================================
 * DISPOSITIVO DE ENTRADA
 * ============================================================ */

void graphics_set_input_device(
    Graphics *graphics,
    unsigned port,
    InputDevice device
) {
    if (graphics == NULL ||
        port >= 2 ||
        device < INPUT_DEVICE_KEYBOARD ||
        device > INPUT_DEVICE_GAMEPAD) {
        return;
    }

    graphics->input_devices[port] = device;

    graphics->controller_states[port] = 0;
    graphics->gamepad_states[port] = 0;
    graphics->gamepad_axis_states[port] = 0;

    memset(
        graphics->gamepad_axis_values[port],
        0,
        sizeof(graphics->gamepad_axis_values[port])
    );

    graphics_save_controls(graphics);
}

/* ============================================================
 * TECLADO
 * ============================================================ */

static void update_controller_key(
    Graphics *graphics,
    SDL_Scancode key,
    bool pressed
) {
    if (graphics == NULL ||
        key == SDL_SCANCODE_UNKNOWN) {
        return;
    }

    for (unsigned port = 0; port < 2; port++) {
        for (unsigned button = 0;
             button < CONTROLLER_BUTTON_COUNT;
             button++) {

            if (graphics->controller_keys[port][button] != key) {
                continue;
            }

            uint8_t mask = (uint8_t)(1u << button);

            if (pressed) {
                graphics->controller_states[port] |= mask;
            } else {
                graphics->controller_states[port] &=
                    (uint8_t)~mask;
            }
        }
    }
}

static void capture_keyboard_key(
    Graphics *graphics,
    SDL_Scancode key
) {
    if (graphics == NULL ||
        !graphics->capturing_input ||
        key == SDL_SCANCODE_UNKNOWN ||
        graphics->capture_port >= 2 ||
        graphics->capture_button >= CONTROLLER_BUTTON_COUNT) {
        return;
    }

    unsigned port = graphics->capture_port;
    unsigned button = graphics->capture_button;

    graphics->controller_keys[port][button] = key;

    graphics->capturing_input = false;

    graphics_save_controls(graphics);

    printf(
        "[CONTROLLER] Tecla configurada: %s\n",
        SDL_GetScancodeName(key)
    );
}

/* ============================================================
 * GAMECONTROLLERS
 * ============================================================ */

static int find_gamepad_port(
    const Graphics *graphics,
    SDL_JoystickID instance_id
) {
    if (graphics == NULL) {
        return -1;
    }

    for (int port = 0;
         port < GRAPHICS_MAX_GAMEPADS;
         port++) {

        if (graphics->gamepads[port] != NULL &&
            graphics->gamepad_ids[port] == instance_id) {
            return port;
        }
    }

    return -1;
}

static void open_gamepad(
    Graphics *graphics,
    int device_index
) {
    if (graphics == NULL ||
        !SDL_IsGameController(device_index)) {
        return;
    }

    for (int port = 0;
         port < GRAPHICS_MAX_GAMEPADS;
         port++) {

        if (graphics->gamepads[port] != NULL) {
            continue;
        }

        SDL_GameController *controller =
            SDL_GameControllerOpen(device_index);

        if (controller == NULL) {
            fprintf(
                stderr,
                "[CONTROLLER] Erro ao abrir joystick: %s\n",
                SDL_GetError()
            );

            return;
        }

        SDL_Joystick *joystick =
            SDL_GameControllerGetJoystick(controller);

        graphics->gamepads[port] = controller;

        graphics->gamepad_ids[port] =
            SDL_JoystickInstanceID(joystick);

        graphics->gamepad_states[port] = 0;
        graphics->gamepad_axis_states[port] = 0;

        memset(
            graphics->gamepad_axis_values[port],
            0,
            sizeof(graphics->gamepad_axis_values[port])
        );

        graphics_set_input_device(
            graphics,
            (unsigned)port,
            INPUT_DEVICE_GAMEPAD
        );

        printf(
            "[CONTROLLER] Joystick conectado no jogador %d: %s\n",
            port + 1,
            SDL_GameControllerName(controller)
        );

        return;
    }

    printf("[CONTROLLER] Limite de joysticks atingido.\n");
}

static void close_gamepad(
    Graphics *graphics,
    SDL_JoystickID instance_id
) {
    if (graphics == NULL) {
        return;
    }

    int port = find_gamepad_port(graphics, instance_id);

    if (port < 0) {
        return;
    }

    SDL_GameControllerClose(graphics->gamepads[port]);

    graphics->gamepads[port] = NULL;
    graphics->gamepad_ids[port] = -1;

    graphics->gamepad_states[port] = 0;
    graphics->gamepad_axis_states[port] = 0;

    memset(
        graphics->gamepad_axis_values[port],
        0,
        sizeof(graphics->gamepad_axis_values[port])
    );

    graphics_set_input_device(
        graphics,
        (unsigned)port,
        INPUT_DEVICE_KEYBOARD
    );

    printf(
        "[CONTROLLER] Joystick desconectado do jogador %d.\n",
        port + 1
    );
}

/* ============================================================
 * CAPTURA E PROCESSAMENTO DOS BOTÕES DIGITAIS
 * ============================================================ */

static void handle_gamepad_button(
    Graphics *graphics,
    const SDL_ControllerButtonEvent *event,
    bool pressed
) {
    if (graphics == NULL || event == NULL) {
        return;
    }

    int port = find_gamepad_port(
        graphics,
        event->which
    );

    if (port < 0 ||
        event->button >= SDL_CONTROLLER_BUTTON_MAX) {
        return;
    }

    printf(
        "[GAMEPAD] Botao: %d | Jogador: %d | Pressionado: %d\n",
        event->button,
        port + 1,
        pressed
    );

    /*
     * Captura de botão digital.
     */

    if (graphics->capturing_input &&
        graphics->capture_port == (unsigned)port &&
        pressed &&
        graphics->capture_button < CONTROLLER_BUTTON_COUNT) {

        unsigned button = graphics->capture_button;

        graphics->gamepad_buttons[port][button] =
            (SDL_GameControllerButton)event->button;

        graphics->capturing_input = false;

        printf(
            "[CONTROLLER] Jogador %d: comando %u associado ao botao %d.\n",
            port + 1,
            button,
            event->button
        );

        return;
    }

    /*
     * Atualização normal dos botões.
     */

    for (unsigned button = 0;
         button < CONTROLLER_BUTTON_COUNT;
         button++) {

        if (graphics->gamepad_buttons[port][button] !=
            (SDL_GameControllerButton)event->button) {
            continue;
        }

        uint8_t mask = (uint8_t)(1u << button);

        if (pressed) {
            graphics->gamepad_states[port] |= mask;
        } else {
            graphics->gamepad_states[port] &=
                (uint8_t)~mask;
        }
    }
}

static void handle_gamepad_axis(
    Graphics *graphics,
    const SDL_ControllerAxisEvent *event
) {
    if (graphics == NULL || event == NULL) {
        return;
    }

    int port = find_gamepad_port(
        graphics,
        event->which
    );

    if (port < 0 ||
        event->axis >= SDL_CONTROLLER_AXIS_MAX) {
        return;
    }

    Sint16 value = event->value;

    /* Captura de eixo para configuração personalizada. */
    if (graphics->capturing_input &&
        graphics->capture_port == (unsigned)port &&
        graphics->capture_button < CONTROLLER_BUTTON_COUNT) {

        int direction = 0;

        if (is_trigger_axis(event->axis)) {
            if (value > GAMEPAD_AXIS_CAPTURE_THRESHOLD) {
                direction = 1;
            }
        } else {
            if (value < -GAMEPAD_AXIS_CAPTURE_THRESHOLD) {
                direction = -1;
            } else if (value > GAMEPAD_AXIS_CAPTURE_THRESHOLD) {
                direction = 1;
            }
        }

        if (direction != 0) {
            unsigned button = graphics->capture_button;

            graphics->gamepad_axis_bindings[port][button].axis =
                (SDL_GameControllerAxis)event->axis;

            graphics->gamepad_axis_bindings[port][button].direction =
                (int8_t)direction;

            graphics->capturing_input = false;

            graphics_save_controls(graphics);

            printf(
                "[CONTROLLER] Jogador %d: eixo %s (%+d) associado ao comando %u.\n",
                port + 1,
                get_axis_name((SDL_GameControllerAxis)event->axis),
                direction,
                button
            );

            return;
        }
    }

    /* Atualiza o valor do eixo. */
    graphics->gamepad_axis_values[port][event->axis] = value;

    /* Processa os mapeamentos personalizados. */
    uint8_t state = 0;

    for (unsigned button = 0;
         button < CONTROLLER_BUTTON_COUNT;
         button++) {

        GamepadAxisBinding binding =
            graphics->gamepad_axis_bindings[port][button];

        if (binding.axis < 0 ||
            binding.axis >= SDL_CONTROLLER_AXIS_MAX) {
            continue;
        }

        Sint16 axis_value =
            graphics->gamepad_axis_values[port][binding.axis];

        bool active = false;

        if (is_trigger_axis(binding.axis)) {
            active =
                binding.direction > 0 &&
                axis_value > GAMEPAD_AXIS_DEADZONE;
        } else if (binding.direction < 0) {
            active = axis_value < -GAMEPAD_AXIS_DEADZONE;
        } else if (binding.direction > 0) {
            active = axis_value > GAMEPAD_AXIS_DEADZONE;
        }

        if (active) {
            state |= (uint8_t)(1u << button);
        }
    }

    /*
     * Os dois analógicos controlam as mesmas direções.
     * LEFTX e RIGHTX: horizontal.
     * LEFTY e RIGHTY: vertical.
     */

    Sint16 left_x =
        graphics->gamepad_axis_values[port][SDL_CONTROLLER_AXIS_LEFTX];

    Sint16 left_y =
        graphics->gamepad_axis_values[port][SDL_CONTROLLER_AXIS_LEFTY];

    Sint16 right_x =
        graphics->gamepad_axis_values[port][SDL_CONTROLLER_AXIS_RIGHTX];

    Sint16 right_y =
        graphics->gamepad_axis_values[port][SDL_CONTROLLER_AXIS_RIGHTY];

    if (left_x < -GAMEPAD_AXIS_DEADZONE ||
        right_x < -GAMEPAD_AXIS_DEADZONE) {
        state |= (uint8_t)(1u << CONTROLLER_LEFT);
    }

    if (left_x > GAMEPAD_AXIS_DEADZONE ||
        right_x > GAMEPAD_AXIS_DEADZONE) {
        state |= (uint8_t)(1u << CONTROLLER_RIGHT);
    }

    if (left_y < -GAMEPAD_AXIS_DEADZONE ||
        right_y < -GAMEPAD_AXIS_DEADZONE) {
        state |= (uint8_t)(1u << CONTROLLER_UP);
    }

    if (left_y > GAMEPAD_AXIS_DEADZONE ||
        right_y > GAMEPAD_AXIS_DEADZONE) {
        state |= (uint8_t)(1u << CONTROLLER_DOWN);
    }

    graphics->gamepad_axis_states[port] = state;
}

/* ============================================================
 * ESTADO FINAL DO CONTROLE
 * ============================================================ */

uint8_t graphics_get_controller_state(
    const Graphics *graphics,
    unsigned port
) {
    if (graphics == NULL || port >= 2) {
        return 0;
    }

    return (uint8_t)(
        graphics->controller_states[port] |
        graphics->gamepad_states[port] |
        graphics->gamepad_axis_states[port]
    );
}

/* ============================================================
 * INICIALIZAÇÃO
 * ============================================================ */

int graphics_init(Graphics *graphics) {
    if (graphics == NULL) {
        return -1;
    }

    memset(graphics, 0, sizeof(Graphics));

    graphics->active_menu = -1;
    graphics->speed_multiplier = 1;

    snprintf(
        graphics->rom_name,
        sizeof(graphics->rom_name),
        "Nenhuma ROM carregada"
    );

    snprintf(
        graphics->status_text,
        sizeof(graphics->status_text),
        "Aguardando"
    );

    for (int i = 0; i < GRAPHICS_MAX_GAMEPADS; i++) {
        graphics->gamepad_ids[i] = -1;
    }

    if (SDL_Init(
        SDL_INIT_VIDEO |
        SDL_INIT_GAMECONTROLLER |
        SDL_INIT_AUDIO
    ) != 0) {

        fprintf(
            stderr,
            "Erro SDL: %s\n",
            SDL_GetError()
        );

        return -1;
    }

    SDL_GameControllerEventState(SDL_ENABLE);

    graphics_restore_default_controls(graphics);
    graphics_load_controls(graphics);

    if (TTF_Init() != 0) {
        fprintf(
            stderr,
            "Erro SDL_ttf: %s\n",
            TTF_GetError()
        );

        SDL_Quit();
        return -1;
    }

    /*
     * A fonte e distribuida em resources/ ao lado do executavel.
     * SDL_GetBasePath retorna um caminho UTF-8 terminado no separador.
     */
    char *base_path = SDL_GetBasePath();

    if (base_path != NULL) {
        char font_path[1024];

        int font_path_length = snprintf(
            font_path,
            sizeof(font_path),
            "%sresources/DejaVuSans.ttf",
            base_path
        );

        if (font_path_length >= 0 &&
            (size_t)font_path_length < sizeof(font_path)) {
            graphics->font = TTF_OpenFont(font_path, 14);
        }

        SDL_free(base_path);
    }

    /*
     * Fallback para a fonte Arial do Windows caso o recurso nao esteja
     * presente. A distribuicao final deve incluir DejaVuSans.ttf.
     */
    if (graphics->font == NULL) {
        graphics->font = TTF_OpenFont(
            "C:/Windows/Fonts/arial.ttf",
            14
        );
    }

    if (graphics->font == NULL) {
        fprintf(
            stderr,
            "Erro ao carregar fonte: %s\n",
            TTF_GetError()
        );

        graphics_free(graphics);
        return -1;
    }

    graphics->window = SDL_CreateWindow(
        "NES Emulator",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );

    if (graphics->window == NULL) {
        fprintf(
            stderr,
            "Erro ao criar janela: %s\n",
            SDL_GetError()
        );

        graphics_free(graphics);
        return -1;
    }

    graphics->renderer = SDL_CreateRenderer(
        graphics->window,
        -1,
        SDL_RENDERER_ACCELERATED
    );

    if (graphics->renderer == NULL) {
        graphics->renderer = SDL_CreateRenderer(
            graphics->window,
            -1,
            SDL_RENDERER_SOFTWARE
        );
    }

    if (graphics->renderer == NULL) {
        fprintf(
            stderr,
            "Erro renderer: %s\n",
            SDL_GetError()
        );

        graphics_free(graphics);
        return -1;
    }

    SDL_SetHint(
        SDL_HINT_RENDER_SCALE_QUALITY,
        "0"
    );

    graphics->texture = SDL_CreateTexture(
        graphics->renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        NES_SCREEN_WIDTH,
        NES_SCREEN_HEIGHT
    );

    if (graphics->texture == NULL) {
        fprintf(
            stderr,
            "Erro textura: %s\n",
            SDL_GetError()
        );

        graphics_free(graphics);
        return -1;
    }
        /* ========================================================
     * INICIALIZAÇÃO DO ÁUDIO SDL
     * ======================================================== */

    SDL_AudioSpec desired_audio;
    SDL_zero(desired_audio);

    desired_audio.freq = GRAPHICS_AUDIO_SAMPLE_RATE;
    desired_audio.format = AUDIO_S16SYS;
    desired_audio.channels = GRAPHICS_AUDIO_CHANNELS;
    desired_audio.samples = GRAPHICS_AUDIO_BUFFER_SIZE;
    desired_audio.callback = NULL;

    graphics->audio_device = SDL_OpenAudioDevice(
        NULL,
        0,
        &desired_audio,
        &graphics->audio_spec,
        0
    );

    if (graphics->audio_device != 0) {
        graphics->audio_initialized = true;

        SDL_PauseAudioDevice(
            graphics->audio_device,
            0
        );

        printf(
            "[AUDIO] Dispositivo iniciado: %d Hz, %d canal(is).\n",
            graphics->audio_spec.freq,
            graphics->audio_spec.channels
        );
    } else {
        graphics->audio_initialized = false;

        fprintf(
            stderr,
            "[AUDIO] Nao foi possivel iniciar o audio: %s\n",
            SDL_GetError()
        );
    }
    for (int i = 0;
         i < NES_SCREEN_WIDTH * NES_SCREEN_HEIGHT;
         i++) {

        graphics->framebuffer[i] = 0xFF000000;
    }

    graphics->initialized = true;
    graphics->running = true;

    /* Detecta controles já conectados. */

    int joystick_count = SDL_NumJoysticks();

    for (int i = 0; i < joystick_count; i++) {
        open_gamepad(graphics, i);
    }

    printf(
        "[GRAPHICS] Inicializado. Joysticks encontrados: %d\n",
        joystick_count
    );

    return 0;
}


/* ============================================================
 * APRESENTAÇÃO
 * ============================================================ */

void graphics_present(Graphics *graphics) {
    if (graphics == NULL ||
        !graphics->initialized) {
        return;
    }

    SDL_SetRenderDrawColor(
        graphics->renderer,
        0,
        0,
        0,
        255
    );

    SDL_RenderClear(graphics->renderer);

    draw_game_area(graphics);
    draw_menu_bar(graphics);
    draw_dropdown(graphics);
    draw_status_bar(graphics);

    SDL_RenderPresent(graphics->renderer);
}

/* ============================================================
 * EVENTOS DA JANELA PRINCIPAL
 * ============================================================ */

GraphicsAction graphics_handle_events(Graphics *graphics) {
    if (graphics == NULL ||
        !graphics->initialized) {
        return GRAPHICS_ACTION_NONE;
    }

    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {

            case SDL_QUIT:
                return GRAPHICS_ACTION_EXIT;

            /* Teclado */

            case SDL_KEYDOWN:

                if (!event.key.repeat &&
                    event.key.keysym.sym == SDLK_ESCAPE) {

                    if (graphics->capturing_input) {
                        graphics->capturing_input = false;
                        break;
                    }

                    if (graphics->active_menu >= 0) {
                        graphics->active_menu = -1;
                    } else {
                        return GRAPHICS_ACTION_EXIT;
                    }
                }

                if (!event.key.repeat &&
                    graphics->capturing_input &&
                    graphics->capture_port < 2 &&
                    graphics->input_devices[
                        graphics->capture_port
                    ] == INPUT_DEVICE_KEYBOARD) {

                    capture_keyboard_key(
                        graphics,
                        event.key.keysym.scancode
                    );

                    break;
                }

                if (!event.key.repeat) {
                    update_controller_key(
                        graphics,
                        event.key.keysym.scancode,
                        true
                    );
                }

                break;

            case SDL_KEYUP:

                update_controller_key(
                    graphics,
                    event.key.keysym.scancode,
                    false
                );

                break;

            /* GameControllers */

            case SDL_CONTROLLERDEVICEADDED:

                open_gamepad(
                    graphics,
                    event.cdevice.which
                );

                break;

            case SDL_CONTROLLERDEVICEREMOVED:

                close_gamepad(
                    graphics,
                    event.cdevice.which
                );

                break;

            case SDL_CONTROLLERAXISMOTION:

                handle_gamepad_axis(
                    graphics,
                    &event.caxis
                );

                break;

            case SDL_CONTROLLERBUTTONDOWN:

                handle_gamepad_button(
                    graphics,
                    &event.cbutton,
                    true
                );

                break;

            case SDL_CONTROLLERBUTTONUP:

                handle_gamepad_button(
                    graphics,
                    &event.cbutton,
                    false
                );

                break;

            /* Janela */

            case SDL_WINDOWEVENT:

                if (event.window.event ==
                    SDL_WINDOWEVENT_FOCUS_LOST) {

                    graphics->controller_states[0] = 0;
                    graphics->controller_states[1] = 0;

                    graphics->gamepad_states[0] = 0;
                    graphics->gamepad_states[1] = 0;

                    graphics->gamepad_axis_states[0] = 0;
                    graphics->gamepad_axis_states[1] = 0;

                    memset(
                        graphics->gamepad_axis_values,
                        0,
                        sizeof(graphics->gamepad_axis_values)
                    );
                }

                break;

            /* Mouse e menus */

            case SDL_MOUSEBUTTONDOWN:

                if (event.button.button != SDL_BUTTON_LEFT) {
                    break;
                }

                {
                    int x = event.button.x;
                    int y = event.button.y;

                    if (y < NES_MENU_HEIGHT) {
                        for (int i = 0; i < MENU_COUNT; i++) {
                            if (x >= menus[i].x &&
                                x < menus[i].x + menus[i].width) {

                                if (graphics->active_menu == i) {
                                    graphics->active_menu = -1;
                                } else {
                                    graphics->active_menu = i;
                                }

                                break;
                            }
                        }

                        break;
                    }

                    if (graphics->active_menu >= 0) {
                        Menu *menu =
                            &menus[graphics->active_menu];

                        int item =
                            (y - NES_MENU_HEIGHT) /
                            MENU_ITEM_HEIGHT;

                        if (x >= menu->x &&
                            x < menu->x + menu->width + 75 &&
                            item >= 0 &&
                            item < menu->item_count) {

                            int selected_menu =
                                graphics->active_menu;

                            graphics->active_menu = -1;

                            if (selected_menu == 0) {
                                switch (item) {
                                    case 0:
                                        return GRAPHICS_ACTION_OPEN_ROM;

                                    case 1:
                                        return GRAPHICS_ACTION_CLOSE_ROM;

                                    case 2:
                                        return GRAPHICS_ACTION_EXIT;
                                }
                            }

                            if (selected_menu == 1) {
                                switch (item) {
                                    case 0:
                                        return GRAPHICS_ACTION_TOGGLE_PAUSE;

                                    case 1:
                                        return GRAPHICS_ACTION_RESET;

                                    case 2:
                                        return GRAPHICS_ACTION_SPEED_1X;

                                    case 3:
                                        return GRAPHICS_ACTION_SPEED_2X;
                                }
                            }

                            if (selected_menu == 2) {
                                return GRAPHICS_ACTION_CONTROLS;
                            }

                            if (selected_menu == 3) {
                                return GRAPHICS_ACTION_ABOUT;
                            }
                        }

                        graphics->active_menu = -1;
                    }
                }

                break;

            default:
                break;
        }
    }

    return GRAPHICS_ACTION_NONE;
}

/* ============================================================
 * DIÁLOGO DE CONFIGURAÇÃO - ESTILO WINDOWS XP
 * ============================================================ */

static void controls_dialog_text(
    SDL_Renderer *renderer,
    TTF_Font *font,
    const char *text,
    int x,
    int y,
    SDL_Color color
) {
    if (renderer == NULL || font == NULL || text == NULL) {
        return;
    }

    SDL_Surface *surface = TTF_RenderUTF8_Blended(
        font,
        text,
        color
    );

    if (surface == NULL) {
        return;
    }

    SDL_Texture *texture = SDL_CreateTextureFromSurface(
        renderer,
        surface
    );

    if (texture != NULL) {
        SDL_Rect rect = {
            x,
            y,
            surface->w,
            surface->h
        };

        SDL_RenderCopy(
            renderer,
            texture,
            NULL,
            &rect
        );

        SDL_DestroyTexture(texture);
    }

    SDL_FreeSurface(surface);
}

static void controls_dialog_rect(
    SDL_Renderer *renderer,
    int x,
    int y,
    int w,
    int h,
    SDL_Color color
) {
    SDL_Rect rect = {x, y, w, h};

    SDL_SetRenderDrawColor(
        renderer,
        color.r,
        color.g,
        color.b,
        color.a
    );

    SDL_RenderFillRect(renderer, &rect);
}

static void controls_dialog_outline(
    SDL_Renderer *renderer,
    int x,
    int y,
    int w,
    int h,
    SDL_Color color
) {
    SDL_Rect rect = {x, y, w, h};

    SDL_SetRenderDrawColor(
        renderer,
        color.r,
        color.g,
        color.b,
        color.a
    );

    SDL_RenderDrawRect(renderer, &rect);
}

/* ============================================================
 * PADRÕES INDIVIDUAIS
 * ============================================================ */

static void controls_restore_player_defaults(
    Graphics *graphics,
    unsigned port
) {
    if (graphics == NULL || port >= 2) {
        return;
    }

    graphics->capturing_input = false;

    graphics->input_devices[port] = INPUT_DEVICE_KEYBOARD;

    graphics->controller_states[port] = 0;
    graphics->gamepad_states[port] = 0;
    graphics->gamepad_axis_states[port] = 0;

    memset(
        graphics->gamepad_axis_values[port],
        0,
        sizeof(graphics->gamepad_axis_values[port])
    );

    for (unsigned i = 0;
         i < CONTROLLER_BUTTON_COUNT;
         i++) {

        graphics->controller_keys[port][i] =
            SDL_SCANCODE_UNKNOWN;

        graphics->gamepad_buttons[port][i] =
            SDL_CONTROLLER_BUTTON_INVALID;

        graphics->gamepad_axis_bindings[port][i].axis =
            SDL_CONTROLLER_AXIS_INVALID;

        graphics->gamepad_axis_bindings[port][i].direction = 0;
    }

    if (port == 0) {
        graphics->controller_keys[port][CONTROLLER_A] =
            SDL_SCANCODE_X;

        graphics->controller_keys[port][CONTROLLER_B] =
            SDL_SCANCODE_Z;

        graphics->controller_keys[port][CONTROLLER_SELECT] =
            SDL_SCANCODE_RSHIFT;

        graphics->controller_keys[port][CONTROLLER_START] =
            SDL_SCANCODE_RETURN;

        graphics->controller_keys[port][CONTROLLER_UP] =
            SDL_SCANCODE_UP;

        graphics->controller_keys[port][CONTROLLER_DOWN] =
            SDL_SCANCODE_DOWN;

        graphics->controller_keys[port][CONTROLLER_LEFT] =
            SDL_SCANCODE_LEFT;

        graphics->controller_keys[port][CONTROLLER_RIGHT] =
            SDL_SCANCODE_RIGHT;
    }

    graphics->gamepad_buttons[port][CONTROLLER_A] =
        SDL_CONTROLLER_BUTTON_A;

    graphics->gamepad_buttons[port][CONTROLLER_B] =
        SDL_CONTROLLER_BUTTON_B;

    graphics->gamepad_buttons[port][CONTROLLER_SELECT] =
        SDL_CONTROLLER_BUTTON_BACK;

    graphics->gamepad_buttons[port][CONTROLLER_START] =
        SDL_CONTROLLER_BUTTON_START;

    graphics->gamepad_buttons[port][CONTROLLER_UP] =
        SDL_CONTROLLER_BUTTON_DPAD_UP;

    graphics->gamepad_buttons[port][CONTROLLER_DOWN] =
        SDL_CONTROLLER_BUTTON_DPAD_DOWN;

    graphics->gamepad_buttons[port][CONTROLLER_LEFT] =
        SDL_CONTROLLER_BUTTON_DPAD_LEFT;

    graphics->gamepad_buttons[port][CONTROLLER_RIGHT] =
        SDL_CONTROLLER_BUTTON_DPAD_RIGHT;

    /* Analógico esquerdo padrão */

    graphics->gamepad_axis_bindings[port][CONTROLLER_LEFT].axis =
        SDL_CONTROLLER_AXIS_LEFTX;

    graphics->gamepad_axis_bindings[port][CONTROLLER_LEFT].direction =
        -1;

    graphics->gamepad_axis_bindings[port][CONTROLLER_RIGHT].axis =
        SDL_CONTROLLER_AXIS_LEFTX;

    graphics->gamepad_axis_bindings[port][CONTROLLER_RIGHT].direction =
        1;

    graphics->gamepad_axis_bindings[port][CONTROLLER_UP].axis =
        SDL_CONTROLLER_AXIS_LEFTY;

    graphics->gamepad_axis_bindings[port][CONTROLLER_UP].direction =
        -1;

    graphics->gamepad_axis_bindings[port][CONTROLLER_DOWN].axis =
        SDL_CONTROLLER_AXIS_LEFTY;

    graphics->gamepad_axis_bindings[port][CONTROLLER_DOWN].direction =
        1;
}

/* ============================================================
 * DESENHO DA JANELA DE CONFIGURAÇÃO
 * ============================================================ */

static void controls_dialog_draw(
    SDL_Renderer *renderer,
    TTF_Font *font,
    unsigned port,
    const InputDevice devices[2],
    int selected_button,
    bool waiting,
    Graphics *graphics
) {
    SDL_Color background = {236, 240, 247, 255};
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color dark = {35, 48, 65, 255};
    SDL_Color blue = {49, 106, 197, 255};
    SDL_Color blue_light = {214, 230, 250, 255};
    SDL_Color border = {150, 170, 195, 255};
    SDL_Color gray = {100, 110, 125, 255};

    InputDevice device = devices[port];

    SDL_SetRenderDrawColor(
        renderer,
        background.r,
        background.g,
        background.b,
        background.a
    );

    SDL_RenderClear(renderer);

    /* Cabeçalho */

    controls_dialog_rect(
        renderer,
        0,
        0,
        CONTROLS_WINDOW_WIDTH,
        42,
        blue
    );

    controls_dialog_text(
        renderer,
        font,
        "Configurar controles",
        18,
        12,
        white
    );

    controls_dialog_text(
        renderer,
        font,
        "NES Emulator",
        665,
        12,
        white
    );

    /* Jogador */

    controls_dialog_text(
        renderer,
        font,
        "Jogador:",
        22,
        62,
        dark
    );

    controls_dialog_rect(
        renderer,
        115,
        55,
        110,
        32,
        port == 0 ? blue : white
    );

    controls_dialog_rect(
        renderer,
        232,
        55,
        110,
        32,
        port == 1 ? blue : white
    );

    controls_dialog_outline(
        renderer,
        115,
        55,
        110,
        32,
        border
    );

    controls_dialog_outline(
        renderer,
        232,
        55,
        110,
        32,
        border
    );

    controls_dialog_text(
        renderer,
        font,
        "Jogador 1",
        132,
        64,
        port == 0 ? white : dark
    );

    controls_dialog_text(
        renderer,
        font,
        "Jogador 2",
        249,
        64,
        port == 1 ? white : dark
    );

    /* Dispositivo */

    controls_dialog_text(
        renderer,
        font,
        "Dispositivo:",
        22,
        108,
        dark
    );

    controls_dialog_rect(
        renderer,
        115,
        101,
        110,
        32,
        device == INPUT_DEVICE_KEYBOARD ? blue : white
    );

    controls_dialog_rect(
        renderer,
        232,
        101,
        110,
        32,
        device == INPUT_DEVICE_GAMEPAD ? blue : white
    );

    controls_dialog_outline(
        renderer,
        115,
        101,
        110,
        32,
        border
    );

    controls_dialog_outline(
        renderer,
        232,
        101,
        110,
        32,
        border
    );

    controls_dialog_text(
        renderer,
        font,
        "Teclado",
        143,
        110,
        device == INPUT_DEVICE_KEYBOARD ? white : dark
    );

    controls_dialog_text(
        renderer,
        font,
        "Gamepad",
        258,
        110,
        device == INPUT_DEVICE_GAMEPAD ? white : dark
    );

    controls_dialog_rect(
        renderer,
        18,
        148,
        510,
        1,
        border
    );

    controls_dialog_text(
        renderer,
        font,
        "Mapeamento dos botoes",
        22,
        160,
        dark
    );

    static const char *button_names[] = {
        "A",
        "B",
        "Select",
        "Start",
        "Cima",
        "Baixo",
        "Esquerda",
        "Direita"
    };

    for (int i = 0; i < CONTROLLER_BUTTON_COUNT; i++) {
        int column = i / 4;
        int row = i % 4;

        int x = 22 + column * 250;
        int y = 198 + row * 43;

        SDL_Color field_color =
            selected_button == i ? blue_light : white;

        controls_dialog_text(
            renderer,
            font,
            button_names[i],
            x,
            y + 8,
            dark
        );

        controls_dialog_rect(
            renderer,
            x + 78,
            y,
            155,
            32,
            field_color
        );

        controls_dialog_outline(
            renderer,
            x + 78,
            y,
            155,
            32,
            selected_button == i ? blue : border
        );

        char value[64] = "Nao definido";

        if (device == INPUT_DEVICE_KEYBOARD) {
            SDL_Scancode key =
                graphics->controller_keys[port][i];

            const char *name = SDL_GetScancodeName(key);

            if (name != NULL && name[0] != '\0') {
                snprintf(
                    value,
                    sizeof(value),
                    "%s",
                    name
                );
            }
        } else {
            int mapped_button =
                graphics->gamepad_buttons[port][i];

            const char *name = NULL;

            if (mapped_button != SDL_CONTROLLER_BUTTON_INVALID) {
                name = SDL_GameControllerGetStringForButton(
                    (SDL_GameControllerButton)mapped_button
                );
            }

            GamepadAxisBinding axis =
                graphics->gamepad_axis_bindings[port][i];

            if (name != NULL) {
                snprintf(
                    value,
                    sizeof(value),
                    "%s",
                    name
                );
            }

            if (axis.axis >= 0 &&
                axis.axis < SDL_CONTROLLER_AXIS_MAX) {

                char axis_text[32];

                snprintf(
                    axis_text,
                    sizeof(axis_text),
                    "%s%c",
                    get_axis_name(axis.axis),
                    axis.direction < 0 ? '-' : '+'
                );

                if (name != NULL) {
                    snprintf(
                        value,
                        sizeof(value),
                        "%.18s / %s",
                        name,
                        axis_text
                    );
                } else {
                    snprintf(
                        value,
                        sizeof(value),
                        "%s",
                        axis_text
                    );
                }
            }
        }

        controls_dialog_text(
            renderer,
            font,
            value,
            x + 86,
            y + 8,
            dark
        );
    }

    controls_dialog_text(
        renderer,
        font,
        "Selecione um campo para alterar o comando.",
        22,
        390,
        gray
    );

    if (device == INPUT_DEVICE_GAMEPAD) {
        int connected = 0;

        for (int i = 0; i < GRAPHICS_MAX_GAMEPADS; i++) {
            if (graphics->gamepads[i] != NULL) {
                connected++;
            }
        }

        char status[80];

        snprintf(
            status,
            sizeof(status),
            "Gamepads conectados: %d",
            connected
        );

        controls_dialog_text(
            renderer,
            font,
            status,
            22,
            414,
            gray
        );
    }

    if (waiting) {
        controls_dialog_text(
            renderer,
            font,
            device == INPUT_DEVICE_KEYBOARD
                ? "Pressione uma tecla..."
                : "Pressione um botao ou mova um eixo...",
            22,
            414,
            blue
        );
    }

    /* Área direita: somente texto */

    controls_dialog_text(
        renderer,
        font,
        "Configuracao de entrada",
        560,
        175,
        dark
    );

    controls_dialog_text(
        renderer,
        font,
        "Selecione um dos campos",
        560,
        205,
        gray
    );

    controls_dialog_text(
        renderer,
        font,
        "para alterar o comando",
        560,
        228,
        gray
    );

    controls_dialog_text(
        renderer,
        font,
        "correspondente do jogador.",
        560,
        251,
        gray
    );

    controls_dialog_text(
        renderer,
        font,
        "As alteracoes serao aplicadas",
        560,
        300,
        gray
    );

    controls_dialog_text(
        renderer,
        font,
        "apos confirmar em OK.",
        560,
        323,
        gray
    );

    /* Botões inferiores */

    controls_dialog_rect(
        renderer,
        450,
        455,
        100,
        30,
        white
    );

    controls_dialog_rect(
        renderer,
        558,
        455,
        110,
        30,
        white
    );

    controls_dialog_rect(
        renderer,
        676,
        455,
        120,
        30,
        blue
    );

    controls_dialog_outline(
        renderer,
        450,
        455,
        100,
        30,
        border
    );

    controls_dialog_outline(
        renderer,
        558,
        455,
        110,
        30,
        border
    );

    controls_dialog_outline(
        renderer,
        676,
        455,
        120,
        30,
        (SDL_Color){30, 75, 145, 255}
    );

    controls_dialog_text(
        renderer,
        font,
        "Padrao",
        477,
        463,
        dark
    );

    controls_dialog_text(
        renderer,
        font,
        "Cancelar",
        580,
        463,
        dark
    );

    controls_dialog_text(
        renderer,
        font,
        "OK",
        721,
        463,
        white
    );

    SDL_RenderPresent(renderer);
}

/* ============================================================
 * JANELA DE CONFIGURAÇÃO DOS CONTROLES
 * ============================================================ */

void graphics_show_controls_dialog(Graphics *graphics) {
    if (graphics == NULL || !graphics->initialized) {
        return;
    }

    SDL_Window *window = SDL_CreateWindow(
        "Configurar controles",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        CONTROLS_WINDOW_WIDTH,
        CONTROLS_WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );

    if (window == NULL) {
        fprintf(
            stderr,
            "Erro ao criar janela: %s\n",
            SDL_GetError()
        );

        return;
    }

    SDL_SetWindowModalFor(window, graphics->window);

    SDL_Renderer *renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_SOFTWARE
    );

    if (renderer == NULL) {
        SDL_DestroyWindow(window);
        return;
    }

    /* Backup das configurações */

    SDL_Scancode old_keys[2][CONTROLLER_BUTTON_COUNT];

    SDL_GameControllerButton
        old_buttons[2][CONTROLLER_BUTTON_COUNT];

    GamepadAxisBinding
        old_axis_bindings[2][CONTROLLER_BUTTON_COUNT];

    InputDevice old_devices[2];

    memcpy(
        old_keys,
        graphics->controller_keys,
        sizeof(old_keys)
    );

    memcpy(
        old_buttons,
        graphics->gamepad_buttons,
        sizeof(old_buttons)
    );

    memcpy(
        old_axis_bindings,
        graphics->gamepad_axis_bindings,
        sizeof(old_axis_bindings)
    );

    memcpy(
        old_devices,
        graphics->input_devices,
        sizeof(old_devices)
    );

    /* Dispositivos temporários */

    InputDevice temp_devices[2] = {
        graphics->input_devices[0],
        graphics->input_devices[1]
    };

    unsigned port = 0;

    int selected_button = -1;

    bool waiting = false;
    bool running = true;
    bool save = false;

    graphics->capturing_input = false;

    while (running) {
        SDL_Event event;

        while (SDL_PollEvent(&event)) {

            if (event.type == SDL_QUIT) {
                graphics->capturing_input = false;
                waiting = false;
                running = false;
                save = false;
                break;
            }

            /* Teclado */

            if (event.type == SDL_KEYDOWN &&
                event.key.repeat == 0) {

                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    graphics->capturing_input = false;
                    waiting = false;
                    running = false;
                    save = false;
                    break;
                }

                if (waiting &&
                    temp_devices[port] == INPUT_DEVICE_KEYBOARD &&
                    selected_button >= 0) {

                    graphics->controller_keys[port][selected_button] =
                        event.key.keysym.scancode;

                    graphics->capturing_input = false;
                    waiting = false;

                    printf(
                        "[CONTROLLER] Jogador %u: tecla configurada: %s\n",
                        port + 1,
                        SDL_GetScancodeName(
                            event.key.keysym.scancode
                        )
                    );

                    continue;
                }
            }

            if (event.type == SDL_KEYUP) {
                update_controller_key(
                    graphics,
                    event.key.keysym.scancode,
                    false
                );

                continue;
            }

            /* Botões do gamepad */

            if (event.type == SDL_CONTROLLERBUTTONDOWN ||
                event.type == SDL_CONTROLLERBUTTONUP) {

                handle_gamepad_button(
                    graphics,
                    &event.cbutton,
                    event.type == SDL_CONTROLLERBUTTONDOWN
                );

                waiting = graphics->capturing_input;

                continue;
            }

            /* Conexão de gamepad */

            if (event.type == SDL_CONTROLLERDEVICEADDED) {
                open_gamepad(
                    graphics,
                    event.cdevice.which
                );

                continue;
            }

            if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
                close_gamepad(
                    graphics,
                    event.cdevice.which
                );

                if (graphics->capture_port == port) {
                    graphics->capturing_input = false;
                    waiting = false;
                }

                continue;
            }

            /* Eixos e gatilhos */

            if (event.type == SDL_CONTROLLERAXISMOTION) {
                handle_gamepad_axis(
                    graphics,
                    &event.caxis
                );

                waiting = graphics->capturing_input;

                continue;
            }

            /* Mouse */

            if (event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {

                int x = event.button.x;
                int y = event.button.y;

                /* Jogador */

                if (y >= 55 && y <= 87) {
                    if (x >= 115 && x <= 225) {
                        port = 0;

                        graphics->capturing_input = false;
                        waiting = false;
                        selected_button = -1;

                    } else if (x >= 232 && x <= 342) {
                        port = 1;

                        graphics->capturing_input = false;
                        waiting = false;
                        selected_button = -1;
                    }

                    continue;
                }

                /* Dispositivo */

                if (y >= 101 && y <= 133) {
                    if (x >= 115 && x <= 225) {
                        temp_devices[port] =
                            INPUT_DEVICE_KEYBOARD;

                        graphics->capturing_input = false;
                        waiting = false;
                        selected_button = -1;

                    } else if (x >= 232 && x <= 342) {
                        temp_devices[port] =
                            INPUT_DEVICE_GAMEPAD;

                        graphics->capturing_input = false;
                        waiting = false;
                        selected_button = -1;
                    }

                    continue;
                }

                /* Campos de mapeamento */

                if (y >= 198 && y < 370) {
                    int row = (y - 198) / 43;

                    if (row >= 0 && row < 4) {
                        if (x >= 100 && x <= 255) {
                            selected_button = row;

                        } else if (x >= 350 && x <= 505) {
                            selected_button = row + 4;
                        } else {
                            selected_button = -1;
                        }

                        if (selected_button >= 0) {
                            graphics->capture_port = port;

                            graphics->capture_button =
                                (ControllerButton)selected_button;

                            graphics->capturing_input =
                                temp_devices[port] ==
                                INPUT_DEVICE_GAMEPAD;

                            waiting = true;
                        }
                    }

                    continue;
                }

                /* Restaurar padrões */

                if (y >= 455 && y <= 485 &&
                    x >= 450 && x <= 550) {

                    controls_restore_player_defaults(
                        graphics,
                        port
                    );

                    temp_devices[port] =
                        INPUT_DEVICE_KEYBOARD;

                    selected_button = -1;

                    graphics->capturing_input = false;
                    waiting = false;

                    continue;
                }

                /* Cancelar */

                if (y >= 455 && y <= 485 &&
                    x >= 558 && x <= 668) {

                    graphics->capturing_input = false;
                    waiting = false;

                    running = false;
                    save = false;

                    break;
                }

                /* OK */

                if (y >= 455 && y <= 485 &&
                    x >= 676 && x <= 796) {

                    graphics->capturing_input = false;
                    waiting = false;

                    running = false;
                    save = true;

                    break;
                }
            }
        }

        if (!running) {
            break;
        }

        controls_dialog_draw(
            renderer,
            graphics->font,
            port,
            temp_devices,
            selected_button,
            waiting,
            graphics
        );

        SDL_Delay(16);
    }

    graphics->capturing_input = false;

    if (save) {
        graphics->input_devices[0] = temp_devices[0];
        graphics->input_devices[1] = temp_devices[1];

        graphics_save_controls(graphics);

        printf(
            "[CONTROLLER] Configuracoes salvas.\n"
        );

    } else {
        memcpy(
            graphics->controller_keys,
            old_keys,
            sizeof(old_keys)
        );

        memcpy(
            graphics->gamepad_buttons,
            old_buttons,
            sizeof(old_buttons)
        );

        memcpy(
            graphics->gamepad_axis_bindings,
            old_axis_bindings,
            sizeof(old_axis_bindings)
        );

        memcpy(
            graphics->input_devices,
            old_devices,
            sizeof(old_devices)
        );

        graphics_save_controls(graphics);

        printf(
            "[CONTROLLER] Alteracoes descartadas.\n"
        );
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
}

/* ============================================================
 * STATUS
 * ============================================================ */

void graphics_set_status(
    Graphics *graphics,
    const char *rom_name,
    const char *status,
    unsigned speed
) {
    if (graphics == NULL) {
        return;
    }

    if (rom_name != NULL) {
        snprintf(
            graphics->rom_name,
            sizeof(graphics->rom_name),
            "%s",
            rom_name
        );
    }

    if (status != NULL) {
        snprintf(
            graphics->status_text,
            sizeof(graphics->status_text),
            "%s",
            status
        );
    }

    graphics->speed_multiplier = speed;
}

/* ============================================================
 * FRAMEBUFFER
 * ============================================================ */

void graphics_update_framebuffer(
    Graphics *graphics,
    const uint32_t *framebuffer
) {
    if (graphics == NULL ||
        framebuffer == NULL) {
        return;
    }

    memcpy(
        graphics->framebuffer,
        framebuffer,
        sizeof(graphics->framebuffer)
    );
}

/* ============================================================
 * SELEÇÃO DE ROM
 * ============================================================ */

int graphics_select_rom(
    char *path,
    size_t path_size
) {
    if (path == NULL || path_size == 0 || path_size > INT_MAX) {
        return -1;
    }

    path[0] = '\0';

    /*
     * O dialogo Win32 trabalha com UTF-16. O restante do emulador
     * recebe UTF-8, por isso convertemos o caminho antes de retornar.
     */
    wchar_t selected_path[32768] = L"";

    static const wchar_t file_filter[] =
        L"ROMs do Nintendo NES (*.nes;*.zip)\0"
        L"*.nes;*.zip\0"
        L"Todos os arquivos (*.*)\0"
        L"*.*\0"
        L"\0";

    OPENFILENAMEW dialog;
    ZeroMemory(&dialog, sizeof(dialog));

    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = NULL;
    dialog.lpstrFilter = file_filter;
    dialog.nFilterIndex = 1;
    dialog.lpstrFile = selected_path;
    dialog.nMaxFile = (DWORD)(sizeof(selected_path) / sizeof(selected_path[0]));
    dialog.lpstrTitle = L"Selecionar ROM do Nintendo NES";
    dialog.Flags =
        OFN_FILEMUSTEXIST |
        OFN_PATHMUSTEXIST |
        OFN_EXPLORER |
        OFN_HIDEREADONLY |
        OFN_NOCHANGEDIR;
    dialog.lpstrDefExt = L"nes";

    if (!GetOpenFileNameW(&dialog)) {
        DWORD dialog_error = CommDlgExtendedError();

        /* Erro zero significa que o usuario cancelou a selecao. */
        return dialog_error == 0 ? 1 : -1;
    }

    int utf8_size = WideCharToMultiByte(
        CP_UTF8,
        WC_ERR_INVALID_CHARS,
        selected_path,
        -1,
        NULL,
        0,
        NULL,
        NULL
    );

    if (utf8_size <= 0 || (size_t)utf8_size > path_size) {
        return -1;
    }

    if (WideCharToMultiByte(
            CP_UTF8,
            WC_ERR_INVALID_CHARS,
            selected_path,
            -1,
            path,
            (int)path_size,
            NULL,
            NULL
        ) <= 0) {
        path[0] = '\0';
        return -1;
    }

    return 0;
}

bool graphics_audio_available(const Graphics *graphics) {
    return graphics != NULL &&
           graphics->audio_initialized &&
           graphics->audio_device != 0;
}

void graphics_audio_queue(
    Graphics *graphics,
    const int16_t *samples,
    size_t sample_count
) {
    if (!graphics_audio_available(graphics) ||
        samples == NULL ||
        sample_count == 0) {
        return;
    }

    if (sample_count > UINT32_MAX / sizeof(int16_t)) {
        return;
    }

    /*
     * Evita que a fila cresça indefinidamente.
     * Se houver mais de 200 ms de áudio acumulado,
     * descartamos a fila antiga para recuperar a sincronização.
     */
    const Uint32 maximum_queued_bytes =
        (Uint32)(graphics->audio_spec.freq *
                 graphics->audio_spec.channels *
                 sizeof(int16_t) / 5);

    if (SDL_GetQueuedAudioSize(graphics->audio_device) >
        maximum_queued_bytes) {

        SDL_ClearQueuedAudio(graphics->audio_device);
    }

    SDL_QueueAudio(
        graphics->audio_device,
        samples,
        (Uint32)(sample_count * sizeof(int16_t))
    );
}

void graphics_audio_clear(Graphics *graphics) {
    if (!graphics_audio_available(graphics)) {
        return;
    }

    SDL_ClearQueuedAudio(graphics->audio_device);
}

/* ============================================================
 * ENCERRAMENTO
 * ============================================================ */

void graphics_free(Graphics *graphics) {
    if (graphics == NULL) {
        return;
    }
    if (graphics->audio_device != 0) {
    SDL_PauseAudioDevice(
        graphics->audio_device,
        1
    );

    SDL_ClearQueuedAudio(graphics->audio_device);

    SDL_CloseAudioDevice(graphics->audio_device);

    graphics->audio_device = 0;
    graphics->audio_initialized = false;
}
    if (graphics->initialized) {
        graphics_save_controls(graphics);
    }

    for (int i = 0; i < GRAPHICS_MAX_GAMEPADS; i++) {
        if (graphics->gamepads[i] != NULL) {
            SDL_GameControllerClose(graphics->gamepads[i]);
            graphics->gamepads[i] = NULL;
        }

        graphics->gamepad_ids[i] = -1;
    }

    if (graphics->texture != NULL) {
        SDL_DestroyTexture(graphics->texture);
        graphics->texture = NULL;
    }

    if (graphics->renderer != NULL) {
        SDL_DestroyRenderer(graphics->renderer);
        graphics->renderer = NULL;
    }

    if (graphics->window != NULL) {
        SDL_DestroyWindow(graphics->window);
        graphics->window = NULL;
    }

    if (graphics->font != NULL) {
        TTF_CloseFont(graphics->font);
        graphics->font = NULL;
    }

    

    TTF_Quit();
    SDL_Quit();

    graphics->initialized = false;
    graphics->running = false;
}