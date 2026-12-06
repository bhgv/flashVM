/* Copyright (c) 2026 bhgv
 * EN: Copy byte arrays into compact scalar task results without per-byte AS allocation.
 * RU: Копировать массивы байтов в строковые результаты задач без выделений на каждый байт в AS.
 */

#define WORKER_HEX_BYTES (4U * 1024U * 1024U) /* Per-value snapshot limit for the IDE export path. */


/* [GC:] EN: Snapshot one borrowed byte array and return lowercase hex owned by context.
 * RU: Скопировать один заимствованный массив байтов и вернуть строчный hex владельцу context. */
static FVM_Result worker_hex_bytes(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    static const char digits[] = "0123456789abcdef"; /* Hexadecimal character map. */
    unsigned char *bytes;
    unsigned short *text;
    size_t size, at;
    FVM_Result status;
    (void)self;
    (void)state;
    if (argc != 1)
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = fvm_styxrpc_alloc_bytes(context, args, WORKER_HEX_BYTES, &bytes, &size);
    if (status != FVM_OK)
    {
        return status;
    }
    text = malloc((size ? 2 * size : 1) * sizeof(*text));
    if (!text)
    {
        free(bytes);
        return FVM_OUT_OF_MEMORY;
    }
    for (at = 0; at < size; ++at)
    {
        text[2 * at] = digits[bytes[at] >> 4];
        text[2 * at + 1] = digits[bytes[at] & 15U];
    }
    free(bytes);
    status = fvm_value_string_utf16(context, text, 2 * size, out);
    free(text);
    return status;
}
