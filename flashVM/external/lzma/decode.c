/* Copyright (c) 2026 bhgv
 * EN: Restrict the SDK one-shot decoder to the caller's remaining budget.
 * RU: Ограничить однопроходный декодер SDK остатком бюджета вызывающего.
 */
#include "decode.h"
#include "LzmaDec.h"
#include <stdlib.h>

typedef struct FVM_LzmaAllocator
{
    ISzAlloc api;
    size_t remaining;
} FVM_LzmaAllocator;


/* EN: One-shot LzmaDecode allocates only its probability table; charging
 * cumulatively also keeps the limit valid if the SDK later changes.
 * RU: LzmaDecode выделяет только таблицу вероятностей; суммарный учёт
 * сохраняет лимит и при изменении реализации SDK. */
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


static void release(ISzAllocPtr api, void *memory)
{
    (void)api;
    free(memory);
}


FVM_Result fvm_lzma_decode(const unsigned char *props, const unsigned char *input,
    size_t input_size, unsigned char *output, size_t output_size, size_t scratch_limit)
{
    FVM_LzmaAllocator allocator;
    SizeT consumed = input_size;
    SizeT produced = output_size;
    ELzmaStatus status = LZMA_STATUS_NOT_SPECIFIED;
    SRes result;
    if (!props || !input || !output || input_size < 5 || !output_size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    allocator.api.Alloc = allocate;
    allocator.api.Free = release;
    allocator.remaining = scratch_limit;
    /* EN: The caller's output is the dictionary, irrespective of the
     * advertised dictionary size. FINISH_END checks a marker if present.
     * RU: Выход вызывающего служит словарём независимо от размера в props.
     * FINISH_END проверяет маркер конца при его наличии. */
    result = LzmaDecode(output, &produced, input, &consumed, props, LZMA_PROPS_SIZE,
        LZMA_FINISH_END, &status, &allocator.api);
    if (result == SZ_ERROR_MEM)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (result != SZ_OK || consumed != input_size || produced != output_size ||
        (status != LZMA_STATUS_FINISHED_WITH_MARK &&
         status != LZMA_STATUS_MAYBE_FINISHED_WITHOUT_MARK))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return FVM_OK;
}
