/* Copyright (c) 2026 bhgv
 * EN: Run a single-threaded SDK encoder with bounded allocations and cancellation.
 * RU: Запустить однопоточный кодировщик SDK с ограничением памяти и отменой.
 */
#include "encode.h"
#include "LzmaEnc.h"
#include "allocator.h"


typedef struct FVM_LzmaEncodeProgress
{
    ICompressProgress api;   /* SDK vtable first / Таблица SDK в начале. */
    FVM_LzmaProgress notify;  /* Borrowed callback / Заимствованный обработчик. */
    void *user;               /* Callback context / Контекст обработчика. */
    FVM_Result status;       /* Last callback result / Последний результат. */
} FVM_LzmaEncodeProgress;


/* EN: Forward a progress boundary to the owner; byte counts charged by caller.
 * RU: Передать обновление прогресса владельцу; байты учитывает вызывающий. */
static SRes report(ICompressProgressPtr api, UInt64 input, UInt64 output)
{
    FVM_LzmaEncodeProgress *state = (FVM_LzmaEncodeProgress *)api;
    (void)input;
    (void)output;
    state->status = state->notify(state->user);
    return state->status == FVM_OK ? SZ_OK : SZ_ERROR_PROGRESS;
}


/* EN/RU: See encode.h. / См. encode.h. */
FVM_Result fvm_lzma_encode(unsigned char *props, const unsigned char *input,
    size_t input_size, unsigned char *output, size_t *output_size, size_t scratch_limit,
    FVM_LzmaProgress progress, void *user)
{
    FVM_LzmaAllocator allocator;
    FVM_LzmaEncodeProgress state;
    CLzmaEncProps options;
    SizeT properties = LZMA_PROPS_SIZE;
    SizeT produced;
    SRes result;
    if (!props || !input || !input_size || !output || !output_size || !*output_size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    produced = *output_size;
    init_allocator(&allocator, scratch_limit);
    state.api.Progress = report;
    state.notify = progress;
    state.user = user;
    state.status = FVM_OK;
    LzmaEncProps_Init(&options);
    options.level = 3;
    options.dictSize = 1U << 20;
    options.reduceSize = input_size;
    options.numThreads = 1;
    result = LzmaEncode(output, &produced, input, input_size, &options, props,
        &properties, 1, progress ? &state.api : NULL, &allocator.api, &allocator.api);
    if (state.status != FVM_OK)
    {
        return state.status;
    }
    if (result == SZ_ERROR_MEM || result == SZ_ERROR_OUTPUT_EOF)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (result != SZ_OK || properties != LZMA_PROPS_SIZE)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *output_size = produced;
    return FVM_OK;
}
