
#ifndef NES_CONTROLLER_H
#define NES_CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    CONTROLLER_A = 0,
    CONTROLLER_B,
    CONTROLLER_SELECT,
    CONTROLLER_START,
    CONTROLLER_UP,
    CONTROLLER_DOWN,
    CONTROLLER_LEFT,
    CONTROLLER_RIGHT,
    CONTROLLER_BUTTON_COUNT
} ControllerButton;

typedef struct {
    uint8_t buttons;
    uint8_t shift_register;
    bool strobe;
} Controller;

void controller_init(Controller *controller);

void controller_set_button(
    Controller *controller,
    ControllerButton button,
    bool pressed
);

void controller_write(
    Controller *controller,
    uint8_t value
);

uint8_t controller_read(Controller *controller);

#endif
