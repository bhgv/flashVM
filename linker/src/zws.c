/* Copyright (c) 2026 bhgv
 * EN: Emit bounded SWF13..29 ZWS from an existing, counted FWS container.
 * RU: Выдать ограниченный ZWS SWF13..29 из существующего контейнера FWS.
 */
#include "internal.h"
/* EN: Detached builds without the extra SDK retain the old linker functions.
 * RU: Вынесенная сборка без этого SDK сохраняет прежний линкер. */
int swl_zws_available(void)
{
#ifdef SWL_HAVE_ZWS
    return 1;
#else
    return 0;
#endif
}

#ifdef SWL_HAVE_ZWS
#include "LzmaEnc.h"
#include <stdlib.h>
#include <string.h>

#define SWL_ZWS_HEADER 17U /* FWS header, stream length, five properties. */
#define SWL_ZWS_DICTIONARY (1024U * 1024U)
#define SWL_ZWS_SCRATCH (64U * 1024U * 1024U)

/* EN: Charge cumulative SDK allocations rather than trusting its estimate.
 * RU: Учитывать суммарные выделения SDK, не полагаясь на оценку библиотеки. */
typedef struct
{
    ISzAlloc api;
    size_t remaining;
} SwlZwsAllocator;


static void *allocate(ISzAllocPtr api, size_t size)
{
    SwlZwsAllocator *allocator = (SwlZwsAllocator *)api;
    void *result;
    if (!size || size > allocator->remaining)
    {
        return NULL;
    }
    result = malloc(size);
    if (result)
    {
        allocator->remaining -= size;
    }
    return result;
}


static void release(ISzAllocPtr api, void *memory)
{
    (void)api;
    free(memory);
}


/* EN: Store compressed stream length (not including the properties).
 * RU: Записать длину сжатого потока (без байтов свойств). */
static void store_length(unsigned char *bytes, uint32_t size)
{
    unsigned i;
    for (i = 0; i < 4; ++i)
    {
        bytes[i] = (unsigned char)(size >> (i * 8));
    }
}


int swl_encode_zws(const void *fws, size_t size, SwlWriter writer, void *user,
    char *error, size_t capacity)
{
    const unsigned char *source = (const unsigned char *)fws;
    unsigned char *output;
    CLzmaEncProps props;
    SwlZwsAllocator allocator;
    SizeT properties_size = LZMA_PROPS_SIZE;
    SizeT stream_size;
    size_t limit;
    SRes status;
    int ok;
    /* EN: Convert only admitted SWF13..29 wire headers; don't promote earlier
     * SWF/ABC or claim validation of the authored tag stream.
     * RU: Преобразуются только контейнеры SWF13..29, без повышения версии
     * SWF/ABC и без обещания валидации содержимого тегов. */
    if (!source || !writer || size <= 8 || size > SWL_ZWS_MAX_BYTES ||
        (memcmp(source, "FWS", 3) || source[3] < SWL_ZWS_MIN_VERSION ||
            source[3] > SWL_ABC_MAX_VERSION) || swl_u32(source + 4) != size)
    {
        return swl_fail(error, capacity, "Expected counted FWS version 13..29 (up to 64 MiB)");
    }
    /* EN: Allow modest expansion but bound the whole compressed container.
     * RU: Допустить некоторое увеличение, но ограничить весь контейнер. */
    limit = size + size / 8 + 1024;
    if (limit > SWL_ZWS_MAX_BYTES)
    {
        limit = SWL_ZWS_MAX_BYTES;
    }
    output = (unsigned char *)malloc(limit);
    if (!output)
    {
        return swl_fail(error, capacity, "ZWS output allocation failed");
    }
    memcpy(output, source, 8);
    output[0] = 'Z';
    stream_size = limit - SWL_ZWS_HEADER;
    LzmaEncProps_Init(&props);
    props.level = 3;
    props.dictSize = SWL_ZWS_DICTIONARY;
    props.reduceSize = (UInt64)(size - 8);
    props.numThreads = 1;
    props.writeEndMark = 1;
    allocator.api.Alloc = allocate;
    allocator.api.Free = release;
    allocator.remaining = SWL_ZWS_SCRATCH;
    /* EN: Raw LZMA1 and explicit end marker, no XZ or LZMA-alone header.
     * RU: Сырой LZMA1 с явным маркером конца, без заголовка XZ/LZMA-alone. */
    status = LzmaEncode(output + SWL_ZWS_HEADER, &stream_size, source + 8,
        size - 8, &props, output + 12, &properties_size, 1, NULL,
        &allocator.api, &allocator.api);
    if (status != SZ_OK || properties_size != LZMA_PROPS_SIZE ||
        stream_size < 5 || stream_size > limit - SWL_ZWS_HEADER)
    {
        free(output);
        return swl_fail(error, capacity, "ZWS encoder failed or exceeded its output/scratch budget");
    }
    store_length(output + 8, (uint32_t)stream_size);
    ok = writer(user, output, SWL_ZWS_HEADER + stream_size);
    free(output);
    if (!ok)
    {
        return swl_fail(error, capacity, "ZWS writer rejected output");
    }
    return 1;
}
#else

int swl_encode_zws(const void *fws, size_t size, SwlWriter writer, void *user,
    char *error, size_t capacity)
{
    (void)fws;
    (void)size;
    (void)writer;
    (void)user;
    return swl_fail(error, capacity, "ZWS encoder not built (SWL_ENABLE_ZWS)");
}
#endif
