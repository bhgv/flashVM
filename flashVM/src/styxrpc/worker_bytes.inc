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


/* [GC:] EN: Copy the authored movie's borrowed byte parts into one owned FWS.
 * The first part is the complete eight-byte header and bounds the allocation.
 * RU: Скопировать заимствованные блоки ролика в собственный FWS. Первый блок
 * содержит полный восьмибайтовый заголовок и задаёт предел выделения. */
static FVM_Result snapshot_swf(FVM_Context *context, const FVM_Value *parts, unsigned char **bytes, size_t *size)
{
    FVM_Value value;
    uint64_t count;
    unsigned char header[8];
    size_t used, offset;
    uint32_t length;
    unsigned index;
    unsigned char *movie;
    FVM_Result status = FVM_OK;
    if (parts->type != FVM_VALUE_OBJECT ||
        fvm_object_get(context, parts->object, "length", &value) != FVM_OK ||
        !fvm_styxrpc_number(&value, FVM_PAIRED_MOVIE_BYTES, &count) || !count ||
        fvm_object_get(context, parts->object, "0", &value) != FVM_OK ||
        fvm_styxrpc_bytes(context, &value, header, sizeof(header), &used) != FVM_OK ||
        used != sizeof(header) || memcmp(header, "FWS\010", 4))
    {
        return FVM_INVALID_ARGUMENT;
    }
    length = (uint32_t)header[4] | (uint32_t)header[5] << 8 |
        (uint32_t)header[6] << 16 | (uint32_t)header[7] << 24;
    if (length <= sizeof(header) || length > FVM_PAIRED_MOVIE_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    movie = malloc(length);
    if (!movie)
    {
        return FVM_OUT_OF_MEMORY;
    }
    memcpy(movie, header, sizeof(header));
    offset = sizeof(header);
    for (index = 1; status == FVM_OK && index < count; ++index)
    {
        char name[16];
        sprintf(name, "%u", index);
        status = fvm_object_get(context, parts->object, name, &value);
        if (status == FVM_OK)
        {
            status = fvm_styxrpc_bytes(context, &value, movie + offset, length - offset, &used);
            if (status == FVM_OK)
            {
                offset += used;
            }
        }
    }
    if (status != FVM_OK || offset != length)
    {
        free(movie);
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    *bytes = movie;
    *size = length;
    return FVM_OK;
}


/* [GC:] EN: Return compact owned byte parts sized for one file write each.
 * RU: Вернуть собственные компактные блоки по одной файловой записи каждый. */
static FVM_Result movie_parts(FVM_Context *context, const unsigned char *bytes, size_t size, FVM_Value *out)
{
    const unsigned count = (unsigned)((size + FVM_STYXRPC_SCRIPT_BYTES - 1) / FVM_STYXRPC_SCRIPT_BYTES);
    FVM_Value *parts = malloc(count * sizeof(*parts));
    FVM_GCRootScope *roots;
    FVM_Result status;
    if (!parts)
    {
        return FVM_OUT_OF_MEMORY;
    }
    status = fvm_gc_roots_begin(context, &roots);
    if (status == FVM_OK)
    {
        size_t offset = 0;
        unsigned index;
        for (index = 0; index < count && status == FVM_OK; ++index)
        {
            const size_t remaining = size - offset;
            const size_t chunk = remaining < FVM_STYXRPC_SCRIPT_BYTES ? remaining : FVM_STYXRPC_SCRIPT_BYTES;
            status = fvm_styxrpc_byte_value(context, bytes + offset, chunk, parts + index);
            if (status == FVM_OK)
            {
                status = fvm_gc_roots_add(roots, parts + index);
            }
            offset += chunk;
        }
        if (status == FVM_OK)
        {
            status = fvm_exec_literal_array(context, count, parts, out);
        }
        fvm_gc_roots_end(roots);
    }
    free(parts);
    return status;
}


/* [GC:] EN: Compress a movie in this detached context before any file opens.
 * RU: Сжать ролик в отделённом контексте до открытия файла. */
static FVM_Result worker_compress_swf(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    const size_t header_size = 8; /* CWS leaves the original uncompressed extent in its header. */
    unsigned char *raw, *movie;
    size_t size;
    uLongf compressed;
    FVM_Result status;
    int result;
    (void)self;
    (void)state;
    status = argc == 1 ? snapshot_swf(context, args, &raw, &size) : FVM_INVALID_ARGUMENT;
    if (status != FVM_OK)
    {
        return status;
    }
    compressed = compressBound((uLong)(size - header_size));
    movie = malloc(header_size + (size_t)compressed);
    if (!movie)
    {
        free(raw);
        return FVM_OUT_OF_MEMORY;
    }
    memcpy(movie, raw, header_size);
    movie[0] = 'C';
    result = compress2(movie + header_size, &compressed, raw + header_size,
        (uLong)(size - header_size), Z_DEFAULT_COMPRESSION);
    free(raw);
    status = result == Z_OK ? movie_parts(context, movie, header_size + (size_t)compressed, out) :
        result == Z_MEM_ERROR ? FVM_OUT_OF_MEMORY : FVM_ERROR;
    free(movie);
    return status;
}
