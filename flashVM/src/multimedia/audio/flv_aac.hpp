/* Copyright (c) 2026 bhgv
 * EN: Decode configured FLV AAC access units through the optional media backend.
 * RU: Декодировать блоки AAC из FLV с заданной конфигурацией через MEDIA.
 */
#ifndef FVM_FLV_AAC_HPP
#define FVM_FLV_AAC_HPP /* Separate FLV decoding from optional FFmpeg declarations. */

#include "flashvm/multimedia.h"

struct FVM_FLVAACDecoder;


/* EN: Copy counted AudioSpecificConfig into a new owned AAC decoder. Return UNSUPPORTED without MEDIA.
 * RU: Скопировать AudioSpecificConfig указанного размера в новый декодер. Вернуть UNSUPPORTED без MEDIA. */
FVM_Result fvm_flv_aac_open(const unsigned char *config, size_t count, FVM_FLVAACDecoder **out);


/* EN: Decode one bounded raw AAC packet and borrow its packed PCM until the next decode or close.
 * NOT_FOUND means the backend has accepted the packet but has not produced samples.
 * RU: Декодировать пакет AAC и заимствовать его PCM до следующего вызова или закрытия.
 * NOT_FOUND означает, что декодер принял пакет и ещё не выдал сэмплы. */
FVM_Result fvm_flv_aac_decode(FVM_FLVAACDecoder *decoder, const unsigned char *data, size_t count,
                             FVM_MediaFrame *out);


/* EN: Destroy the native decoder and its buffers. / RU: Удалить нативный декодер и его буферы. */
void fvm_flv_aac_close(FVM_FLVAACDecoder *decoder);
#endif
