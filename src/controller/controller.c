
#include "controller.h"

#include <string.h>

/* Inicializa o controle */
void controller_init(Controller *controller) {
    if (controller == NULL) {
        return;
    }

    memset(controller, 0, sizeof(Controller));
}

/* Atualiza o estado de um botão */
void controller_set_button(
    Controller *controller,
    ControllerButton button,
    bool pressed
) {
    if (controller == NULL ||
        (unsigned int)button >= CONTROLLER_BUTTON_COUNT) {
        return;
    }

    uint8_t mask = (uint8_t)(1u << button);

    if (pressed) {
        controller->buttons |= mask;
    } else {
        controller->buttons &= (uint8_t)~mask;
    }
}

/* Recebe escrita no registrador $4016 */
void controller_write(
    Controller *controller,
    uint8_t value
) {
    if (controller == NULL) {
        return;
    }

    bool new_strobe = (value & 1) != 0;

    /*
     * Quando o strobe passa de 1 para 0,
     * captura o estado dos oito botões.
     */
    if (controller->strobe && !new_strobe) {
        controller->shift_register =
            controller->buttons;
    }

    controller->strobe = new_strobe;
}

/* Lê um bit do registrador serial */
uint8_t controller_read(Controller *controller) {
    if (controller == NULL) {
        return 1;
    }

    /*
     * Enquanto o strobe está ativo,
     * retorna continuamente o estado do botão A.
     */
    if (controller->strobe) {
        return controller->buttons & 1;
    }

    /*
     * Lê o próximo botão e desloca o registrador.
     * Depois dos oito botões, retorna 1.
     */
    uint8_t result = controller->shift_register & 1;

    controller->shift_register =
        (uint8_t)((controller->shift_register >> 1) | 0x80);

    return result;
}
