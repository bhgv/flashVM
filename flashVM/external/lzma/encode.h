/* Copyright (c) 2026 bhgv
 * EN: Private, C90-callable bounded LZMA SDK encoder.
 * RU: Внутренний ограниченный кодировщик LZMA SDK с интерфейсом C90.
 */
#ifndef FVM_PRIVATE_LZMA_ENCODE_H
#define FVM_PRIVATE_LZMA_ENCODE_H
#include "flashvm/flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif

/* EN: Return non-OK to stop synchronous encoding at a progress boundary.
 * RU: Вернуть статус ошибки для остановки синхронного кодирования при обновлении прогресса. */
typedef FVM_Result (*FVM_LzmaProgress)(void *user);

/* EN: Encode input into caller-owned output, with five property bytes in props.
 * output_size is capacity on entry and exact produced length on success.
 * scratch_limit bounds cumulative SDK allocations; progress may be null.
 * RU: Сжать вход в буфер вызывающего, пять байт свойств записать в props.
 * output_size на входе — вместимость, при успехе — размер результата.
 * scratch_limit ограничивает суммарные выделения SDK; progress может быть null. */
FVM_Result fvm_lzma_encode(unsigned char *props, const unsigned char *input,
    size_t input_size, unsigned char *output, size_t *output_size, size_t scratch_limit,
    FVM_LzmaProgress progress, void *user);

#ifdef __cplusplus
}
#endif
#endif
