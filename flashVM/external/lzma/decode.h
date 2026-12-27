/* Copyright (c) 2026 bhgv
 * EN: Bounded raw SWF LZMA decoder; no SDK types exposed to the VM.
 * RU: Ограниченный сырой декодер SWF LZMA; типы SDK вне ядра VM.
 */
#ifndef FVM_PRIVATE_LZMA_DECODE_H
#define FVM_PRIVATE_LZMA_DECODE_H
#include "flashvm/flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif

/* EN: Decode exactly one stream into caller storage; props has five bytes.
 * Scratch is bounded separately. No retained buffers or hidden dictionary.
 * RU: Декодировать один поток в память вызывающего; props — пять байтов.
 * Рабочая память ограничена отдельно; скрытого словаря и удержания буферов нет. */
FVM_Result fvm_lzma_decode(const unsigned char *props, const unsigned char *input,
    size_t input_size, unsigned char *output, size_t output_size, size_t scratch_limit);

#ifdef __cplusplus
}
#endif
#endif
