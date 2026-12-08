
#include "controller.h"

#include <assert.h>
#include <stdio.h>

static void test_controller_init(void) {
    Controller controller;

    controller_init(&controller);

    assert(controller.buttons == 0);
    assert(controller.shift_register == 0);
    assert(controller.strobe == false);

    printf("[OK] Inicializacao do controle\n");
}

static void test_button_states(void) {
    Controller controller;

    controller_init(&controller);

    controller_set_button(&controller, CONTROLLER_A, true);
    controller_set_button(&controller, CONTROLLER_RIGHT, true);

    assert(controller.buttons == 0x81);

    controller_set_button(&controller, CONTROLLER_A, false);

    assert(controller.buttons == 0x80);

    printf("[OK] Estados dos botoes\n");
}

static void test_serial_read(void) {
    Controller controller;

    controller_init(&controller);

    /* A, Select, Up e Right pressionados */
    controller_set_button(&controller, CONTROLLER_A, true);
    controller_set_button(&controller, CONTROLLER_SELECT, true);
    controller_set_button(&controller, CONTROLLER_UP, true);
    controller_set_button(&controller, CONTROLLER_RIGHT, true);

    /* Ativa e desativa o strobe para capturar os botoes */
    controller_write(&controller, 1);
    controller_write(&controller, 0);

    const uint8_t expected[8] = {
        1, 0, 1, 0, 1, 0, 0, 1
    };

    for (int i = 0; i < 8; i++) {
        assert(controller_read(&controller) == expected[i]);
    }

    /* Depois dos oito botões, a leitura deve retornar 1 */
    assert(controller_read(&controller) == 1);

    printf("[OK] Leitura serial dos oito botoes\n");
}

static void test_strobe(void) {
    Controller controller;

    controller_init(&controller);

    controller_set_button(&controller, CONTROLLER_A, true);

    controller_write(&controller, 1);

    assert(controller_read(&controller) == 1);

    controller_set_button(&controller, CONTROLLER_A, false);

    assert(controller_read(&controller) == 0);

    printf("[OK] Comportamento do strobe\n");
}

int main(void) {
    test_controller_init();
    test_button_states();
    test_serial_read();
    test_strobe();

    printf("\nTodos os testes do controle passaram!\n");

    return 0;
}
