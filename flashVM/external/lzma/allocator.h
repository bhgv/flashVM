/* Copyright (c) 2026 bhgv
 * EN: Share cumulative allocation bounds for one-shot LZMA SDK calls.
 * RU: Общий суммарный лимит выделения памяти для однопроходных вызовов LZMA SDK.
 */
#ifndef FVM_PRIVATE_LZMA_ALLOCATOR_H
#define FVM_PRIVATE_LZMA_ALLOCATOR_H
#include "7zTypes.h"
#include <stdlib.h>


typedef struct FVM_LzmaAllocator
{
    ISzAlloc api;
    size_t remaining;
} FVM_LzmaAllocator;


/* EN: Charge allocation size cumulatively to the operation, never refund on free.
 * RU: Суммарно учитывать размер выделений операции, не возвращать бюджет при free. */
static void *allocate(ISzAllocPtr api, size_t size)
{
    FVM_LzmaAllocator *allocator = (FVM_LzmaAllocator *)api;
    void *result;
    if (size > allocator->remaining)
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


/* EN: Free SDK-owned memory; do not restore the cumulative budget.
 * RU: Освободить память SDK, не восстанавливая суммарный бюджет. */
static void release(ISzAllocPtr api, void *memory)
{
    (void)api;
    free(memory);
}


/* EN: Initialize an allocator for one synchronous operation, in bytes.
 * RU: Настроить аллокатор одной синхронной операции с лимитом в байтах. */
static void init_allocator(FVM_LzmaAllocator *allocator, size_t limit)
{
    allocator->api.Alloc = allocate;
    allocator->api.Free = release;
    allocator->remaining = limit;
}
#endif
