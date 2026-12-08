#ifndef NES_ROM_LOADER_H
#define NES_ROM_LOADER_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t *data;
    size_t size;
} RomImage;

/*
 * Carrega uma ROM .nes ou uma ROM .nes armazenada em .zip.
 * Retorna 0 em caso de sucesso e -1 em caso de erro.
 */
int rom_loader_load(
    const char *path,
    RomImage *rom,
    char *error,
    size_t error_size
);

/* Libera a memória da ROM carregada. */
void rom_loader_free(RomImage *rom);

#endif