/* Copyright (c) 2026 bhgv
 * EN: Capture streamed source bytes under the selected parser profile.
 * RU: Считать поток исходника с ограничением выбранного профиля парсера.
 */

#define NUMERIC_SOURCE_BYTES (64U * 1024U) /* Numeric and legacy source bytes / байты числового и старых профилей. */


/* EN: Read a borrowed stream, growing only as needed. Return an owned buffer
 * with two trailing zeros and room for the compiler's output copy buffer.
 * On failure, free the buffer and record the reason without publishing output.
 * RU: Считать заимствованный поток, увеличивая буфер по необходимости.
 * Вернуть собственный буфер с двумя нулями и местом для копирования результата.
 * При ошибке освободить буфер и записать причину без публикации результата. */
static unsigned char *source_capture(FILE *input, size_t limit, size_t *length)
{
    const size_t maximum = limit + 1U;
    size_t capacity = NUMERIC_SOURCE_BYTES + 1U;
    size_t used = 0;
    unsigned char *bytes = malloc(capacity + 1U);
    while (bytes)
    {
        used += fread(bytes + used, 1, capacity - used, input);
        if (ferror(input))
        {
            source_error(FIR_DIAG_INPUT, 0, -1, 0, "source read error");
            break;
        }
        if (used > limit)
        {
            source_error(FIR_DIAG_LIMIT, 0, -1, 0,
                limit == NUMERIC_SOURCE_BYTES ? "source exceeds 64 KiB" : "AS3 source exceeds 2 MiB");
            break;
        }
        if (used < capacity)
        {
            bytes[used] = bytes[used + 1U] = 0;
            *length = used;
            return bytes;
        }
        capacity = capacity <= maximum / 2U ? capacity * 2U : maximum;
        unsigned char *larger = realloc(bytes, capacity + 1U);
        if (!larger)
        {
            break;
        }
        bytes = larger;
    }
    free(bytes);
    source_error(FIR_DIAG_RESOURCE, 0, -1, 0, "source buffer allocation failure");
    return NULL;
}
