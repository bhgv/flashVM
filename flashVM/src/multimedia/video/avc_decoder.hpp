/* Copyright (c) 2026 bhgv
 * EN: Private timestamped AVC decoder for FLV, separate from SWF frame selectors.
 * RU: Закрытый декодер AVC с временными отметками для FLV, отдельно от кодеков SWF.
 */
#ifndef FVM_VIDEO_AVC_DECODER_HPP
#define FVM_VIDEO_AVC_DECODER_HPP
#include "../../swf/video.hpp"

#define FVM_AVC_DTS_MAX 0xffffffffUL /* FLV unsigned timestamp bound. / Граница DTS FLV. */
#define FVM_AVC_PTS_MIN (-8388608.0) /* Signed composition minimum at DTS zero. / Минимум PTS. */
#define FVM_AVC_PTS_MAX 4303355902.0 /* UINT32_MAX + INT24_MAX. / Максимум PTS. */

enum FVM_AVCReceive
{
    FVM_AVC_NEEDS_INPUT, /* EN: Decoder needs a packet. RU: Нужен пакет. */
    FVM_AVC_PICTURE,     /* EN: Latest picture can be read. RU: Последний кадр доступен. */
    FVM_AVC_DRAINED      /* EN: End of delayed pictures. RU: Задержанных кадров больше нет. */
};

/* EN: Open the optional native decoder using the counted avcC configuration.
 * RU: Открыть дополнительный нативный декодер по счётной конфигурации avcC. */
bool fvm_avc_decoder_has();
FVM_Result fvm_avc_decoder_create(const unsigned char *config, size_t size, FVM_VideoDecoder **out);

/* EN: Send after receive requested input. A null/zero packet drains at EOF.
 * dts and pts are exact millisecond timestamps from the retained FLV.
 * RU: Отправить после запроса ввода от receive. Пустой пакет завершает поток.
 * dts и pts — точные миллисекундные отметки сохранённого FLV. */
FVM_Result fvm_avc_decoder_send(FVM_VideoDecoder *decoder, const unsigned char *packet,
                                size_t size, unsigned long dts, double pts, bool key);

/* EN: Receive in presentation order; timestamp is valid only for PICTURE.
 * Caller must consume or retain the picture before the next receive.
 * RU: Получить кадр в порядке показа; timestamp действителен только при PICTURE.
 * Вызывающий использует или сохраняет кадр до следующего receive. */
FVM_Result fvm_avc_decoder_receive(FVM_VideoDecoder *decoder, FVM_AVCReceive &state, double &timestamp);
#endif
