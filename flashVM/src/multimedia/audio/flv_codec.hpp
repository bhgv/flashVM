/* Copyright (c) 2026 bhgv
 * EN: Decode FLV AAC and Nellymoser packets through the optional media backend.
 * RU: Декодировать пакеты AAC и Nellymoser из FLV через MEDIA.
 */
#ifndef FVM_FLV_CODEC_HPP
#define FVM_FLV_CODEC_HPP /* Separate FLV decoding from optional FFmpeg declarations. */

#include "flashvm/multimedia.h"

struct FVM_FLVCodec;


/* EN: Copy counted AudioSpecificConfig into a new owned AAC decoder. Return UNSUPPORTED without MEDIA.
 * RU: Скопировать AudioSpecificConfig указанного размера в новый декодер. Вернуть UNSUPPORTED без MEDIA. */
FVM_Result fvm_flv_aac_open(const unsigned char *config, size_t count, FVM_FLVCodec **out);


/* EN: Create an owned mono Nellymoser decoder with the FLV track rate. Return UNSUPPORTED without MEDIA.
 * RU: Создать монофонический декодер Nellymoser с частотой дорожки FLV. Вернуть UNSUPPORTED без MEDIA. */
FVM_Result fvm_flv_nellymoser_open(unsigned int rate, FVM_FLVCodec **out);


/* EN: Decode one bounded raw FLV packet and borrow its packed PCM until the next decode or close.
 * NOT_FOUND means the backend has accepted the packet but has not produced samples.
 * RU: Декодировать один пакет FLV и заимствовать его PCM до следующего вызова или закрытия.
 * NOT_FOUND означает, что декодер принял пакет и ещё не выдал сэмплы. */
FVM_Result fvm_flv_codec_decode(FVM_FLVCodec *decoder, const unsigned char *data, size_t count,
                               FVM_MediaFrame *out);


/* EN: Destroy the native decoder and its buffers. / RU: Удалить нативный декодер и его буферы. */
void fvm_flv_codec_close(FVM_FLVCodec *decoder);
#endif
