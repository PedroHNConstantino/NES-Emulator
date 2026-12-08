#include "rom_loader.h"

#include <assert.h>
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>

#define ROM_DIRECTORY "roms"

static int has_zip_extension(const char *name) {
    size_t len = strlen(name);

    if (len < 4) {
        return 0;
    }

    const char *ext = name + len - 4;

    return tolower((unsigned char)ext[0]) == '.' &&
           tolower((unsigned char)ext[1]) == 'z' &&
           tolower((unsigned char)ext[2]) == 'i' &&
           tolower((unsigned char)ext[3]) == 'p';
}

static void test_load_all_zips(void) {
    DIR *directory = opendir(ROM_DIRECTORY);

    assert(directory != NULL);

    struct dirent *entry;
    int rom_count = 0;

    while ((entry = readdir(directory)) != NULL) {
        if (!has_zip_extension(entry->d_name)) {
            continue;
        }

        char path[1024];

        snprintf(
            path,
            sizeof(path),
            "%s/%s",
            ROM_DIRECTORY,
            entry->d_name
        );

        RomImage rom = {0};
        char error[256] = {0};

        printf("\nTestando: %s\n", entry->d_name);

        int result = rom_loader_load(
            path,
            &rom,
            error,
            sizeof(error)
        );

        if (result != 0) {
            printf("[ERRO] %s\n", error);
        }

        assert(result == 0);
        assert(rom.data != NULL);
        assert(rom.size >= 16);

        /* Verifica a assinatura NES */
        assert(rom.data[0] == 0x4E);
        assert(rom.data[1] == 0x45);
        assert(rom.data[2] == 0x53);
        assert(rom.data[3] == 0x1A);

        printf("[OK] ROM carregada: %zu bytes\n", rom.size);
        printf("[OK] Cabecalho NES valido\n");

        rom_loader_free(&rom);

        assert(rom.data == NULL);
        assert(rom.size == 0);

        printf("[OK] Memoria liberada\n");

        rom_count++;
    }

    closedir(directory);

    assert(rom_count > 0);

    printf("\n[OK] Total de arquivos ZIP testados: %d\n", rom_count);
}

static void test_invalid_file(void) {
    RomImage rom = {0};
    char error[256] = {0};

    int result = rom_loader_load(
        "roms/arquivo_inexistente.zip",
        &rom,
        error,
        sizeof(error)
    );

    assert(result == -1);
    assert(rom.data == NULL);

    printf("[OK] Arquivo inexistente\n");
}

static void test_invalid_extension(void) {
    RomImage rom = {0};
    char error[256] = {0};

    int result = rom_loader_load(
        "roms/arquivo.txt",
        &rom,
        error,
        sizeof(error)
    );

    assert(result == -1);
    assert(rom.data == NULL);

    printf("[OK] Formato nao suportado\n");
}

int main(void) {
    printf("=== NES Emulator - ROM Loader Tests ===\n");

    test_load_all_zips();
    test_invalid_file();
    test_invalid_extension();

    printf("\nTodos os testes do ROM Loader passaram!\n");

    return 0;
}