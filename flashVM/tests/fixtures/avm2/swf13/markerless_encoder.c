/* Copyright (c) 2026 bhgv
 * EN: Independent test-only raw LZMA1 encoder without an end marker.
 *     The liblzma decoder also proves exact byte consumption and rejects markers.
 * RU: Независимый тестовый кодировщик LZMA1 без маркера конца.
 *     Декодер liblzma также проверяет точный расход байтов и запрет маркера.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <lzma.h>

#define INPUT_LIMIT (64UL * 1024UL * 1024UL) /* Test body ceiling / Предел тела теста. */


/* EN: Read a nonempty regular file at path up to INPUT_LIMIT; return owned bytes
 *     and set size, or return NULL after releasing all resources.
 * RU: Прочитать непустой обычный файл path до INPUT_LIMIT; вернуть выделенные
 *     байты и размер size либо NULL, освободив ресурсы.
 */
static unsigned char *read_body(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    long length = -1;
    unsigned char *body = NULL;
    if (file == NULL)
    {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) == 0)
    {
        length = ftell(file);
    }
    if (length > 0 && (unsigned long)length <= INPUT_LIMIT &&
        fseek(file, 0, SEEK_SET) == 0)
    {
        body = (unsigned char *)malloc((size_t)length);
        if (body != NULL && fread(body, 1, (size_t)length, file) != (size_t)length)
        {
            free(body);
            body = NULL;
        }
    }
    if (fclose(file) != 0)
    {
        free(body);
        body = NULL;
    }
    if (body != NULL)
    {
        *size = (size_t)length;
    }
    return body;
}


/* EN: Parse one decimal option text with inclusive maximum; store in result on
 *     success. Caller validates the combined filter properties.
 * RU: Разобрать десятичный параметр text до maximum включительно; при успехе
 *     записать result. Сочетание свойств фильтра проверяет вызывающий код.
 */
static int number(const char *text, unsigned long maximum, unsigned long *result)
{
    char *end = NULL;
    unsigned long value;
    if (*text < '0' || *text > '9')
    {
        return 0;
    }
    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0' || value > maximum)
    {
        return 0;
    }
    *result = value;
    return 1;
}


/* EN: Write borrowed bytes of size to path, including close error checking.
 *     Output belongs to the temporary test directory. Return 1 on success.
 * RU: Записать size заимствованных bytes в path с проверкой ошибки закрытия.
 *     Результат принадлежит временному каталогу теста. При успехе вернуть 1.
 */
static int write_body(const char *path, const unsigned char *bytes, size_t size)
{
    FILE *file = fopen(path, "wb");
    int ok;
    if (file == NULL)
    {
        return 0;
    }
    ok = fwrite(bytes, 1, size, file) == size;
    if (fclose(file) != 0)
    {
        ok = 0;
    }
    return ok;
}


/* EN: Encode body of size using the supplied LZMA1 properties and no marker.
 *     Strictly decode it with the known size and no allowed marker before
 *     writing path; return 1 only on identical bytes and full consumption.
 *     No input ownership is transferred. Scratch is always freed.
 * RU: Закодировать body размера size с заданными свойствами LZMA1 без маркера.
 *     До записи path строго декодировать с известным размером и запретом
 *     маркера; вернуть 1 только при совпадении байтов и полном расходе.
 *     Владение входом не передаётся, временная память всегда освобождается.
 */
static int encode_checked(const unsigned char *body, size_t size,
    lzma_options_lzma *options, const char *path)
{
    lzma_filter filters[2];
    size_t capacity = size * 2 + 4096;
    unsigned char *encoded = (unsigned char *)malloc(capacity);
    unsigned char *decoded = (unsigned char *)malloc(size + 1);
    size_t encoded_size = 0;
    size_t consumed = 0;
    size_t produced = 0;
    int ok = 0;
    filters[0].id = LZMA_FILTER_LZMA1EXT;
    filters[0].options = options;
    filters[1].id = LZMA_VLI_UNKNOWN;
    filters[1].options = NULL;
    options->ext_flags = 0;
    options->ext_size_low = (uint32_t)size;
    options->ext_size_high = 0;
    if (encoded != NULL && decoded != NULL &&
        lzma_raw_buffer_encode(filters, NULL, body, size, encoded,
            &encoded_size, capacity) == LZMA_OK &&
        lzma_raw_buffer_decode(filters, NULL, encoded, &consumed, encoded_size,
            decoded, &produced, size + 1) == LZMA_OK &&
        consumed == encoded_size && produced == size &&
        memcmp(body, decoded, size) == 0)
    {
        ok = write_body(path, encoded, encoded_size);
    }
    free(decoded);
    free(encoded);
    return ok;
}


/* EN: argv supplies input body, output raw stream, dictionary bytes, lc, lp, pb.
 *     Exit zero after independent strict verification, 1 on error, 2 on usage.
 * RU: argv задаёт входное тело, выходной сырой поток, словарь в байтах, lc, lp, pb.
 *     Код 0 после независимой строгой проверки, 1 при ошибке, 2 при неверных аргументах.
 */
int main(int argc, char **argv)
{
    unsigned long dictionary;
    unsigned long lc;
    unsigned long lp;
    unsigned long pb;
    size_t size = 0;
    unsigned char *body;
    lzma_options_lzma options;
    int ok;
    if (argc != 7 || !number(argv[3], 1048576, &dictionary) ||
        dictionary < 4096 || !number(argv[4], 4, &lc) ||
        !number(argv[5], 4, &lp) || lc + lp > 4 || !number(argv[6], 4, &pb))
    {
        fprintf(stderr, "Usage: %s BODY RAW DICTIONARY LC LP PB\n", argv[0]);
        return 2;
    }
    body = read_body(argv[1], &size);
    if (body == NULL || lzma_lzma_preset(&options, 6))
    {
        free(body);
        fprintf(stderr, "Cannot prepare markerless source body\n");
        return 1;
    }
    options.dict_size = (uint32_t)dictionary;
    options.lc = (uint32_t)lc;
    options.lp = (uint32_t)lp;
    options.pb = (uint32_t)pb;
    ok = encode_checked(body, size, &options, argv[2]);
    free(body);
    if (!ok)
    {
        fprintf(stderr, "Markerless LZMA1 encoding or strict verification failed\n");
        return 1;
    }
    printf("PASS liblzma strict markerless stream dict=%lu lc=%lu lp=%lu pb=%lu\n",
        dictionary, lc, lp, pb);
    return 0;
}
