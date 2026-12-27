/* Copyright (c) 2026 bhgv
 * EN: Counted AVC fields in FLV video tags, independent of the decoder SDK.
 * RU: Счётные поля AVC в видеозаписях FLV, независимо от SDK декодера.
 */
#ifndef FVM_FLV_AVC_H
#define FVM_FLV_AVC_H
#include "flashvm/flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif

#define FVM_FLV_AVC_CODEC 7U /* FLV only; never a DefineVideoStream codec. */

typedef enum FVM_FLVAVCPacketKind
{
    FVM_FLV_AVC_CONFIGURATION = 0,
    FVM_FLV_AVC_ACCESS_UNIT = 1,
    FVM_FLV_AVC_END = 2
} FVM_FLVAVCPacketKind;

typedef struct FVM_FLVAVCPacket
{
    FVM_FLVAVCPacketKind kind; /* EN: FLV AVC packet selector. RU: Вид AVC-пакета FLV. */
    long composition_ms;     /* EN: Signed PTS-DTS in milliseconds. RU: Знаковое PTS-DTS в мс. */
    const unsigned char *data; /* EN: Borrowed bounded payload. RU: Заимствованный диапазон. */
    size_t size;              /* EN: Counted payload bytes. RU: Число байтов. */
} FVM_FLVAVCPacket;

/* EN: Inspect the AVC header following the video descriptor, with no decoder calls.
 * RU: Разобрать заголовок AVC после дескриптора видео, не вызывая декодер. */
FVM_Result fvm_flv_avc_packet(const unsigned char *data, size_t size, FVM_FLVAVCPacket *out);

/* EN: Verify AVCDecoderConfigurationRecord and return the NAL prefix width.
 * All SPS/PPS records must fit; malformed input cannot change the output.
 * RU: Проверить AVCDecoderConfigurationRecord и вернуть размер префикса NAL.
 * Все SPS/PPS должны помещаться; ошибочный ввод не меняет результат. */
FVM_Result fvm_flv_avc_configuration(const unsigned char *data, size_t size, unsigned int *nal_length);

/* EN: Validate all length-prefixed NALs before handing an access unit to the SDK.
 * Set idr if an independent coded slice is present. No bitstream decoding here.
 * RU: Проверить все NAL с префиксом длины до передачи пакета SDK.
 * Установить idr при наличии независимого кодированного среза. Без декодирования битов. */
FVM_Result fvm_flv_avc_access_unit(const unsigned char *data, size_t size,
                                   unsigned int nal_length, int *idr);

#ifdef __cplusplus
}
#endif
#endif
