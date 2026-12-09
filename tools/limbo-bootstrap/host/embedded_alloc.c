/* Copyright (c) 2026 bhgv
 * EN: Bound and retire every allocation made by one retained compiler job.
 * RU: Ограничить и освободить все выделения одного задания компилятора.
 */
#include "embedded_internal.h"
#include <stdlib.h>
#include <string.h>

#define LIMBO_JOB_HEAP (128U * 1024U * 1024U) /* Per-job compiler heap budget. */

union LimboEmbeddedAllocation
{
    struct
    {
        LimboEmbeddedAllocation *next;     /* Next live allocation. */
        LimboEmbeddedAllocation *previous; /* Previous live allocation. */
        size_t size;                      /* Payload bytes following the aligned header. */
    } link;
    long double alignment;                 /* Preserve C99 allocation alignment. */
};


/* EN: Allocate aligned compiler bytes and link them to the active job.
 * RU: Выделить выровненные байты и записать их в активное задание. */
void *__wrap_malloc(size_t size)
{
    LimboEmbeddedJob *job = limbo_embedded_job;
    if (!size)
    {
        size = 1;
    }
    if (size > LIMBO_JOB_HEAP - job->allocation_size)
    {
        return NULL;
    }
    LimboEmbeddedAllocation *block = __real_malloc(sizeof(*block) + size);
    if (!block)
    {
        return NULL;
    }
    block->link.previous = NULL;
    block->link.next = job->allocated;
    block->link.size = size;
    if (job->allocated)
    {
        job->allocated->link.previous = block;
    }
    job->allocated = block;
    job->allocation_size += size;
    return block + 1;
}


/* EN: Retire one owned compiler allocation. Accept a null pointer.
 * RU: Освободить выделение компилятора. Допускается null. */
void __wrap_free(void *pointer)
{
    if (!pointer)
    {
        return;
    }
    LimboEmbeddedJob *job = limbo_embedded_job;
    LimboEmbeddedAllocation *block = (LimboEmbeddedAllocation *)pointer - 1;
    if (block->link.previous)
    {
        block->link.previous->link.next = block->link.next;
    }
    else
    {
        job->allocated = block->link.next;
    }
    if (block->link.next)
    {
        block->link.next->link.previous = block->link.previous;
    }
    job->allocation_size -= block->link.size;
    __real_free(block);
}


/* EN: Allocate zero-filled compiler storage after a bounded product check.
 * RU: Выделить обнулённые байты, проверив произведение размеров. */
void *__wrap_calloc(size_t count, size_t width)
{
    if (width && count > LIMBO_JOB_HEAP / width)
    {
        return NULL;
    }
    size_t size = count * width;
    void *result = __wrap_malloc(size);
    return result ? memset(result, 0, size) : NULL;
}


/* EN: Resize one owned allocation, preserving the old storage on failure.
 * RU: Изменить размер выделения, сохранив прежние байты при отказе. */
void *__wrap_realloc(void *old, size_t size)
{
    if (!old)
    {
        return __wrap_malloc(size);
    }
    if (!size)
    {
        __wrap_free(old);
        return NULL;
    }
    LimboEmbeddedAllocation *block = (LimboEmbeddedAllocation *)old - 1;
    void *result = __wrap_malloc(size);
    if (result)
    {
        memcpy(result, old, size < block->link.size ? size : block->link.size);
        __wrap_free(old);
    }
    return result;
}


/* EN: Duplicate a NUL-terminated or explicitly capped compiler string.
 * RU: Скопировать строку компилятора до NUL либо до указанного предела. */
char *__wrap_strndup(const char *text, size_t limit)
{
    size_t size = 0;
    while (size < limit && text[size])
    {
        ++size;
    }
    char *result = __wrap_malloc(size + 1);
    if (result)
    {
        memcpy(result, text, size);
        result[size] = 0;
    }
    return result;
}


/* EN: Duplicate a compiler string in the active heap.
 * RU: Скопировать строку в кучу активного задания. */
char *__wrap_strdup(const char *text)
{
    return __wrap_strndup(text, strlen(text));
}


/* EN: Free every block still owned after success, rejection or cancellation.
 * RU: Освободить оставшиеся блоки после успеха, ошибки либо отмены. */
void limbo_embedded_release_heap(void)
{
    while (limbo_embedded_job->allocated)
    {
        __wrap_free(limbo_embedded_job->allocated + 1);
    }
}
