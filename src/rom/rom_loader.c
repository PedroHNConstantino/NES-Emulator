#include "rom_loader.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    #include <wchar.h>
#endif

#include <zip.h>

#define ROM_LOADER_READ_CHUNK (1024u * 1024u)

static void set_error(char *error, size_t error_size, const char *message)
{
    if (error != NULL && error_size > 0) {
        (void)snprintf(error, error_size, "%s", message != NULL ? message : "Erro desconhecido.");
    }
}

static int has_extension(const char *path, const char *extension)
{
    const char *dot;
    size_t i;

    if (path == NULL || extension == NULL) {
        return 0;
    }

    dot = strrchr(path, '.');
    if (dot == NULL) {
        return 0;
    }

    for (i = 0; extension[i] != '\0' && dot[i] != '\0'; ++i) {
        if (tolower((unsigned char)dot[i]) != tolower((unsigned char)extension[i])) {
            return 0;
        }
    }

    return extension[i] == '\0' && dot[i] == '\0';
}

#ifdef _WIN32
static wchar_t *utf8_to_wide(const char *utf8)
{
    int required;
    wchar_t *wide;

    if (utf8 == NULL || utf8[0] == '\0') {
        return NULL;
    }

    required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, NULL, 0);
    if (required <= 0) {
        return NULL;
    }

    wide = (wchar_t *)malloc((size_t)required * sizeof(wchar_t));
    if (wide == NULL) {
        return NULL;
    }

    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, wide, required) <= 0) {
        free(wide);
        return NULL;
    }

    return wide;
}
#endif

static FILE *open_rom_file(const char *path)
{
#ifdef _WIN32
    wchar_t *wide_path = utf8_to_wide(path);
    FILE *file;

    if (wide_path == NULL) {
        return NULL;
    }

    file = _wfopen(wide_path, L"rb");
    free(wide_path);
    return file;
#else
    return fopen(path, "rb");
#endif
}

static int load_nes_file(const char *path, RomImage *rom, char *error, size_t error_size)
{
    FILE *file;
    long file_size;
    uint8_t *data;
    size_t bytes_read;

    file = open_rom_file(path);
    if (file == NULL) {
        set_error(error, error_size, "Não foi possível abrir o arquivo da ROM.");
        return 0;
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        set_error(error, error_size, "Não foi possível acessar o tamanho do arquivo da ROM.");
        fclose(file);
        return 0;
    }

    file_size = ftell(file);
    if (file_size <= 0) {
        set_error(error, error_size, "O arquivo da ROM está vazio ou possui tamanho inválido.");
        fclose(file);
        return 0;
    }

    if ((uintmax_t)file_size > (uintmax_t)SIZE_MAX) {
        set_error(error, error_size, "O arquivo da ROM é grande demais para a memória disponível.");
        fclose(file);
        return 0;
    }

    if (fseek(file, 0, SEEK_SET) != 0) {
        set_error(error, error_size, "Não foi possível voltar ao início do arquivo da ROM.");
        fclose(file);
        return 0;
    }

    data = (uint8_t *)malloc((size_t)file_size);
    if (data == NULL) {
        set_error(error, error_size, "Memória insuficiente para carregar a ROM.");
        fclose(file);
        return 0;
    }

    bytes_read = fread(data, 1, (size_t)file_size, file);
    if (bytes_read != (size_t)file_size) {
        set_error(error, error_size, "Erro ao ler os dados do arquivo da ROM.");
        free(data);
        fclose(file);
        return 0;
    }

    fclose(file);
    rom->data = data;
    rom->size = (size_t)file_size;
    return 1;
}

#ifdef _WIN32
static zip_t *open_zip_archive(const char *path, zip_error_t *zip_error)
{
    wchar_t *wide_path;
    zip_source_t *source;
    zip_t *archive;

    wide_path = utf8_to_wide(path);
    if (wide_path == NULL) {
        zip_error_set(zip_error, ZIP_ER_INVAL, 0);
        return NULL;
    }

    source = zip_source_win32w_create(wide_path, 0, -1, zip_error);
    free(wide_path);

    if (source == NULL) {
        return NULL;
    }

    archive = zip_open_from_source(source, ZIP_RDONLY, zip_error);
    if (archive == NULL) {
        zip_source_free(source);
        return NULL;
    }

    return archive;
}
#else
static zip_t *open_zip_archive(const char *path, zip_error_t *zip_error)
{
    int zip_error_code = ZIP_ER_OK;
    zip_t *archive;

    archive = zip_open(path, ZIP_RDONLY, &zip_error_code);
    if (archive == NULL) {
        zip_error_set(zip_error, zip_error_code, 0);
    }

    return archive;
}
#endif

static int load_zip_file(const char *path, RomImage *rom, char *error, size_t error_size)
{
    zip_error_t zip_error;
    zip_t *archive;
    zip_int64_t entry_count;
    zip_uint64_t rom_index = 0;
    zip_uint64_t i;
    unsigned int rom_matches = 0;
    zip_stat_t stat;
    zip_file_t *zip_file;
    uint8_t *data;
    size_t total_read = 0;

    zip_error_init(&zip_error);
    archive = open_zip_archive(path, &zip_error);
    if (archive == NULL) {
        const char *message = zip_error_strerror(&zip_error);
        set_error(error, error_size, message);
        zip_error_fini(&zip_error);
        return 0;
    }

    entry_count = zip_get_num_entries(archive, 0);
    if (entry_count < 0) {
        set_error(error, error_size, zip_strerror(archive));
        zip_discard(archive);
        zip_error_fini(&zip_error);
        return 0;
    }

    for (i = 0; i < (zip_uint64_t)entry_count; ++i) {
        const char *entry_name = zip_get_name(archive, i, 0);

        if (entry_name != NULL && has_extension(entry_name, ".nes")) {
            rom_index = i;
            ++rom_matches;
        }
    }

    if (rom_matches == 0) {
        set_error(error, error_size, "O arquivo ZIP não contém nenhuma ROM com extensão .nes.");
        zip_discard(archive);
        zip_error_fini(&zip_error);
        return 0;
    }

    if (rom_matches > 1) {
        set_error(error, error_size, "O arquivo ZIP contém mais de uma ROM .nes. Deixe apenas uma ROM no ZIP.");
        zip_discard(archive);
        zip_error_fini(&zip_error);
        return 0;
    }

    zip_stat_init(&stat);
    if (zip_stat_index(archive, rom_index, 0, &stat) != 0 ||
        (stat.valid & ZIP_STAT_SIZE) == 0 || stat.size == 0) {
        set_error(error, error_size, "Não foi possível obter o tamanho da ROM dentro do ZIP.");
        zip_discard(archive);
        zip_error_fini(&zip_error);
        return 0;
    }

    if (stat.size > (zip_uint64_t)SIZE_MAX) {
        set_error(error, error_size, "A ROM dentro do ZIP é grande demais para a memória disponível.");
        zip_discard(archive);
        zip_error_fini(&zip_error);
        return 0;
    }

    data = (uint8_t *)malloc((size_t)stat.size);
    if (data == NULL) {
        set_error(error, error_size, "Memória insuficiente para extrair a ROM do ZIP.");
        zip_discard(archive);
        zip_error_fini(&zip_error);
        return 0;
    }

    zip_file = zip_fopen_index(archive, rom_index, 0);
    if (zip_file == NULL) {
        set_error(error, error_size, zip_strerror(archive));
        free(data);
        zip_discard(archive);
        zip_error_fini(&zip_error);
        return 0;
    }

    while (total_read < (size_t)stat.size) {
        size_t remaining = (size_t)stat.size - total_read;
        zip_uint64_t chunk_size = (zip_uint64_t)(remaining > ROM_LOADER_READ_CHUNK
                                                   ? ROM_LOADER_READ_CHUNK
                                                   : remaining);
        zip_int64_t bytes_read = zip_fread(zip_file, data + total_read, chunk_size);

        if (bytes_read <= 0) {
            set_error(error, error_size, "Erro ao extrair os dados da ROM dentro do ZIP.");
            zip_fclose(zip_file);
            free(data);
            zip_discard(archive);
            zip_error_fini(&zip_error);
            return 0;
        }

        total_read += (size_t)bytes_read;
    }

    if (zip_fclose(zip_file) != 0) {
        set_error(error, error_size, "Erro ao finalizar a leitura da ROM dentro do ZIP.");
        free(data);
        zip_discard(archive);
        zip_error_fini(&zip_error);
        return 0;
    }

    zip_discard(archive);
    zip_error_fini(&zip_error);

    rom->data = data;
    rom->size = total_read;
    return 1;
}

int rom_loader_load(const char *path, RomImage *rom, char *error, size_t error_size)
{
    if (rom == NULL) {
        set_error(error, error_size, "Estrutura de ROM inválida.");
        return -1;
    }

    rom->data = NULL;
    rom->size = 0;

    if (path == NULL || path[0] == '#') {
        set_error(error, error_size, "Nenhum arquivo de ROM foi selecionado.");
        return -1;
    }

    if (has_extension(path, ".nes")) {
        if (!load_nes_file(path, rom, error, error_size)) {
            return -1;
        }
    } else if (has_extension(path, ".zip")) {
        if (!load_zip_file(path, rom, error, error_size)) {
            return -1;
        }
    } else {
        set_error(error, error_size, "Formato não suportado. Selecione um arquivo .nes ou .zip.");
        return -1;
    }

    if (error != NULL && error_size > 0) {
        error[0] = '#';
    }

    return 0;
}

void rom_loader_free(RomImage *rom)
{
    if (rom == NULL) {
        return;
    }

    free(rom->data);
    rom->data = NULL;
    rom->size = 0;
}