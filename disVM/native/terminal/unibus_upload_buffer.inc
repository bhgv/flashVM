/* Copyright (c) 2026 bhgv
 * EN: Shared incremental storage for exact contiguous Styx uploads.
 * RU: Общее поэтапное хранилище для непрерывных загрузок Styx заданной длины.
 */

typedef struct UploadBuffer
{
    unsigned char *bytes; /* Owned until the complete file commits. */
    size_t size;          /* Exact payload extent after the header. */
    size_t header;        /* Exact header width; zero before admission. */
    size_t capacity;      /* Allocated storage, grows with the confirmed prefix. */
    size_t used;          /* Contiguous acknowledged payload bytes. */
} UploadBuffer;


/* EN: Decode four or eight borrowed size bytes before recording the wire header width.
 * RU: Разобрать четыре или восемь заимствованных байтов длины до записи размера заголовка. */
static int upload_size(UploadBuffer *buffer, const unsigned char *bytes, size_t count,
    size_t header, int empty_allowed)
{
    uint64_t size = 0;
    for (size_t i = 0; i < count; i++)
    {
        size = (size << 8) | bytes[i];
    }
    if ((!size && !empty_allowed) || size > PTRDIFF_MAX || size > INT64_MAX - header)
    {
        return 0;
    }
    buffer->size = (size_t)size;
    buffer->header = header;
    return 1;
}


/* EN: Stage one contiguous fragment. The caller advances used after committing its write.
 * RU: Подготовить следующий фрагмент. Вызывающий двигает used после подтверждения записи. */
static char *upload_copy(UploadBuffer *buffer, const char *bytes, size_t count, vlong offset)
{
    if ((uvlong)offset != (uint64_t)buffer->used + buffer->header ||
        !count || count > buffer->size - buffer->used)
    {
        return Ebadarg;
    }
    size_t end = buffer->used + count;
    if (end > buffer->capacity)
    {
        size_t capacity = buffer->capacity < buffer->size / 2 ? buffer->capacity * 2 : buffer->size;
        if (capacity < end)
        {
            capacity = end;
        }
        unsigned char *grown = realloc(buffer->bytes, capacity);
        if (!grown)
        {
            return Eperm;
        }
        buffer->bytes = grown;
        buffer->capacity = capacity;
    }
    memcpy(buffer->bytes + buffer->used, bytes, count);
    return nil;
}
