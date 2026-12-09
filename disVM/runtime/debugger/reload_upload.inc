/* Copyright (c) 2026 bhgv
 * EN: Stage one private Dis debugger upload in memory on its supervisor.
 * RU: Собирать один приватный образ Dis в памяти супервизора отладчика.
 */

#define RELOAD_CHUNK_BYTES 512U /* Fits twice in the bounded debugger command line. */

typedef struct
{
    unsigned char *image;   /* Owned Dis buffer until replacement consumes it. */
    unsigned char *symbols; /* Owned symbol map until replacement consumes it. */
    size_t sizes[2];        /* Exact lengths to receive, image first. */
    size_t received[2];     /* Next allowed offsets, image first. */
} ReloadUpload;

static ReloadUpload upload; /* Only the private pipe supervisor accesses it. */
static int reload_memory; /* Current admitted replacement takes the staged buffers. */


/* EN: Drop both stages on abort, retry or transport shutdown.
 * RU: Освободить оба буфера при отмене, повторе или остановке транспорта. */
static void clear_upload(void)
{
    free(upload.image);
    free(upload.symbols);
    memset(&upload, 0, sizeof(upload));
}


/* EN: Convert one lowercase hex digit, or return -1 for bad input.
 * RU: Преобразовать одну строчную hex-цифру или вернуть -1 при ошибке. */
static int upload_digit(char digit)
{
    if (digit >= '0' && digit <= '9')
    {
        return digit - '0';
    }
    return digit >= 'a' && digit <= 'f' ? digit - 'a' + 10 : -1;
}


/* EN: Decode the next exact extent, without advancing for invalid hex data.
 * RU: Декодировать следующий диапазон, не продвигаясь при неверном hex. */
static int upload_chunk(unsigned part, unsigned offset, const char *hex)
{
    const size_t length = strlen(hex);
    if (!upload.image || part >= 2 || offset != upload.received[part] ||
        !length || (length & 1) || length / 2 > RELOAD_CHUNK_BYTES ||
        length / 2 > upload.sizes[part] - offset)
    {
        return 0;
    }
    unsigned char *target = part ? upload.symbols : upload.image;
    for (size_t i = 0; i < length; i += 2)
    {
        const int hi = upload_digit(hex[i]), lo = upload_digit(hex[i + 1]);
        if (hi < 0 || lo < 0)
        {
            return 0;
        }
        target[offset + i / 2] = (unsigned char)((hi << 4) | lo);
    }
    upload.received[part] += length / 2;
    return 1;
}


/* EN: Intercept only authenticated private-pipe staging messages. For other
 * commands return zero so the ordinary retained-stop dispatcher can run.
 * RU: Обработать только сообщения подготовки проверенного приватного канала.
 * Остальные передать обычному диспетчеру остановок, вернув ноль. */
static int reload_upload(const char *line, char *output, size_t capacity)
{
    if (dvm_debug_reload_slot() < 0 || strlen(line) <= 34 || line[0] != '@' ||
        memcmp(line + 1, dvm_debug_service.session, 32) || line[33] != ' ')
    {
        return 0;
    }
    line += 34;
    unsigned first, second;
    int consumed = 0;
    int accepted = 0;
    char extra;
    if (!strncmp(line, "reload-begin ", sizeof("reload-begin ") - 1))
    {
        clear_upload();
        if (sscanf(line, "reload-begin %7u %7u %c", &first, &second, &extra) == 2 &&
            first > 4 && first <= DVM_DEBUG_RELOAD_BYTES && second > 0 && second <= DVM_DEBUG_RELOAD_BYTES)
        {
            upload.image = malloc(first);
            upload.symbols = malloc(second);
            if (upload.image && upload.symbols)
            {
                upload.sizes[0] = first;
                upload.sizes[1] = second;
                accepted = 1;
            }
        }
    }
    else if (!strncmp(line, "reload-bytes ", sizeof("reload-bytes ") - 1))
    {
        if (sscanf(line, "reload-bytes %1u %7u%n", &first, &second, &consumed) == 2 &&
            line[consumed] == ' ')
        {
            accepted = upload_chunk(first, second, line + consumed + 1);
        }
    }
    else if (!strcmp(line, "reload-abort"))
    {
        clear_upload();
        accepted = 1;
    }
    else
    {
        return 0;
    }
    if (!accepted)
    {
        clear_upload();
    }
    snprintf(output, capacity, "{\"ok\":%s}\n", accepted ? "true" : "false");
    return 1;
}
