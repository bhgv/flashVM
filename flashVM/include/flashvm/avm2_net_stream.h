/* Copyright (c) 2026 bhgv
 * EN: Release the current playback and displayed pictures of one NetStream.
 * RU: Освободить воспроизведение и показанные кадры одного NetStream.
 */
#ifndef FVM_AVM2_NET_STREAM_H
#define FVM_AVM2_NET_STREAM_H /* Public C89 stream adapter. / Адаптер потока C89. */
#include "flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif


/* [GC:] EN: Stop stream and invalidate its pending transfer, audio and decoded
 * frames; clear its attached Video and StageVideo surfaces. Keep attachments
 * and the connection so play can be called again. context owns the live stream;
 * the caller must retain it and call on the owner thread, outside GC or teardown.
 * May deliver the existing connection-close callback. On an allocation error
 * playback is stopped, but a subset of surfaces may still need clearing; retry
 * is safe. The host C ABI is independent of historical guest API profiles.
 * RU: Остановить stream, отменить ожидающую передачу, звук и декодированные
 * кадры; очистить связанные Video и StageVideo. Сохранить связи и соединение
 * для повторного play. context — владелец живого stream; вызывающая сторона
 * удерживает объект и вызывает API в потоке владельца вне GC и разрушения.
 * Возможен штатный обработчик закрытия соединения. При ошибке выделения
 * воспроизведение остановлено, но часть поверхностей может требовать очистки;
 * повторный вызов безопасен. C ABI хоста не зависит от профилей гостевого API. */
FVM_API FVM_Result fvm_avm2_net_stream_dispose(FVM_Context *context, FVM_Object *stream);



/* [GC:] EN: On the context owner supply one complete MP4 moov (bytes, size,
 * at most 1 MiB) for a retained progressive stream after play returns and
 * before its first FLV byte. serial comes from the data request. Headers
 * and spherical strings are copied on success. No callback during this call.
 * Invalid box or owner returns INVALID_ARGUMENT, stale serial NOT_FOUND,
 * unsupported profile, limits or track selection UNSUPPORTED. Allocation
 * failure returns OUT_OF_MEMORY. A failed call leaves prior data intact.
 * RU: В потоке владельца context после возврата play и до первого байта FLV
 * передать для удерживаемого stream полный блок moov MP4 (bytes, size,
 * до 1 МиБ) с serial запроса данных. При успехе заголовки и строки копируются
 * без вызова скрипта. Ошибка блока или владельца даёт INVALID_ARGUMENT,
 * устаревший serial — NOT_FOUND, профиль, лимиты или выбор дорожки —
 * UNSUPPORTED, нехватка памяти — OUT_OF_MEMORY. Ошибка не меняет данные. */
FVM_API FVM_Result fvm_avm2_net_stream_set_mp4_metadata(FVM_Context *context, FVM_Object *stream,
    unsigned long serial, const void *bytes, size_t size);

#ifdef __cplusplus
}
#endif
#endif
