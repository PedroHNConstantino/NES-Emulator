
#ifndef NES_GRAPHICS_H
#define NES_GRAPHICS_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include "controller.h"

#define NES_SCREEN_WIDTH 256
#define NES_SCREEN_HEIGHT 240
#define NES_WINDOW_SCALE 3
#define NES_MENU_HEIGHT 30
#define NES_STATUS_HEIGHT 24

#define GRAPHICS_MAX_GAMEPADS 2

#define GRAPHICS_AUDIO_SAMPLE_RATE 44100
#define GRAPHICS_AUDIO_CHANNELS 1
#define GRAPHICS_AUDIO_BUFFER_SIZE 1024

typedef enum {
    GRAPHICS_ACTION_NONE,
    GRAPHICS_ACTION_OPEN_ROM,
    GRAPHICS_ACTION_CLOSE_ROM,
    GRAPHICS_ACTION_EXIT,
    GRAPHICS_ACTION_TOGGLE_PAUSE,
    GRAPHICS_ACTION_RESET,
    GRAPHICS_ACTION_SPEED_1X,
    GRAPHICS_ACTION_SPEED_2X,
    GRAPHICS_ACTION_CONTROLS,
    GRAPHICS_ACTION_ABOUT
} GraphicsAction;

typedef enum {
    INPUT_DEVICE_KEYBOARD = 0,
    INPUT_DEVICE_GAMEPAD
} InputDevice;

typedef struct {
    SDL_GameControllerAxis axis;
    int8_t direction;
} GamepadAxisBinding;

typedef struct Graphics {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    TTF_Font *font;

    /* Áudio SDL2 */
    SDL_AudioDeviceID audio_device;
    SDL_AudioSpec audio_spec;
    bool audio_initialized;

    bool initialized;
    bool running;

    int active_menu;

    char rom_name[256];
    char status_text[128];

    unsigned speed_multiplier;

    SDL_Scancode controller_keys[2][CONTROLLER_BUTTON_COUNT];

    SDL_GameControllerButton
        gamepad_buttons[2][CONTROLLER_BUTTON_COUNT];

    GamepadAxisBinding
        gamepad_axis_bindings[2][CONTROLLER_BUTTON_COUNT];

    Sint16 gamepad_axis_values[2][SDL_CONTROLLER_AXIS_MAX];

    uint8_t controller_states[2];
    uint8_t gamepad_states[2];
    uint8_t gamepad_axis_states[2];

    SDL_GameController *gamepads[GRAPHICS_MAX_GAMEPADS];
    SDL_JoystickID gamepad_ids[GRAPHICS_MAX_GAMEPADS];

    InputDevice input_devices[2];

    bool capturing_input;
    unsigned capture_port;
    ControllerButton capture_button;

    uint32_t framebuffer[NES_SCREEN_WIDTH * NES_SCREEN_HEIGHT];

} Graphics;

/* Inicialização e encerramento */
int graphics_init(Graphics *graphics);
void graphics_free(Graphics *graphics);

/* Renderização */
void graphics_present(Graphics *graphics);
void graphics_update_framebuffer(
    Graphics *graphics,
    const uint32_t *framebuffer
);

/* Eventos */
GraphicsAction graphics_handle_events(Graphics *graphics);

/* ROM e status */
int graphics_select_rom(char *path, size_t path_size);

void graphics_set_status(
    Graphics *graphics,
    const char *rom_name,
    const char *status,
    unsigned speed
);

/* Controles */
uint8_t graphics_get_controller_state(
    const Graphics *graphics,
    unsigned port
);

void graphics_set_input_device(
    Graphics *graphics,
    unsigned port,
    InputDevice device
);

/* Configuração persistente */
bool graphics_save_controls(const Graphics *graphics);
bool graphics_load_controls(Graphics *graphics);
void graphics_restore_default_controls(Graphics *graphics);
void graphics_show_controls_dialog(Graphics *graphics);

/* Áudio */
bool graphics_audio_available(const Graphics *graphics);

void graphics_audio_queue(
    Graphics *graphics,
    const int16_t *samples,
    size_t sample_count
);

void graphics_audio_clear(Graphics *graphics);

#endif
