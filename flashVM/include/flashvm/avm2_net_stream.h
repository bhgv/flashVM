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

#ifdef __cplusplus
}
#endif
#endif
