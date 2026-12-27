/* Copyright (c) 2026 bhgv
 * EN: Feed one explicitly authorized host microphone to AVM1 publication.
 * RU: Предоставить публикации AVM1 один явно разрешённый хостом микрофон.
 */
#ifndef FLASHVM_AVM1_MICROPHONE_H
#define FLASHVM_AVM1_MICROPHONE_H /* Public C89 capture boundary. */
#include "multimedia.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_AVM1_MICROPHONE_NAME_MAX_BYTES 1024U /* Limit the copied UTF-8 device label. */
#define FVM_AVM1_MICROPHONE_MAX_SAMPLES 4096U    /* Maximum mono sample frames per owner call. */
#define FVM_AVM1_MICROPHONE_LOW_HZ 5512U        /* FLV's nominal 5 kHz PCM rate. */
#define FVM_AVM1_MICROPHONE_DEFAULT_HZ 11025U   /* FLV's nominal 11 kHz PCM rate. */
#define FVM_AVM1_MICROPHONE_MEDIUM_HZ 22050U    /* FLV's nominal 22 kHz PCM rate. */
#define FVM_AVM1_MICROPHONE_HIGH_HZ 44100U      /* FLV's nominal 44 kHz PCM rate. */
#define FVM_AVM1_MICROPHONE_ECHO_REFERENCE_HZ 4000U /* Actual playback mono reference / Опорный моносигнал. */
#define FVM_AVM1_MICROPHONE_ECHO_MAX_SAMPLES 1024U   /* Up to 256 ms, oldest first / До 256 мс. */


/* [GC:] EN: Copy a UTF-8 microphone label into the context, or revoke it with NULL.
 * Call between script invocations on the owner thread. The host owns the device.
 * RU: Скопировать имя микрофона UTF-8 в контекст или отозвать его с NULL.
 * Вызывать между запусками сценария в потоке-владельце. Устройство принадлежит хосту. */
FVM_API FVM_Result fvm_avm1_set_microphone_source(FVM_Context *context, const char *name);


/* EN: Report the requested mono sample rate in Hz on the owner thread.
 * Zero means neither a publication nor local monitoring needs capture.
 * RU: Вернуть запрошенную частоту моно в Гц в потоке-владельце.
 * Ноль означает, что захват не нужен ни для публикации, ни для локального прослушивания. */
FVM_API FVM_Result fvm_avm1_microphone_rate(FVM_Context *context, unsigned int *rate);


/* [GC:] EN: Borrow one native-endian mono PCM S16 block at the requested rate.
 * Use frame.seconds for the first sample in the host monotonic time base.
 * Without a timestamp, estimate it from receipt time and sample count.
 * NULL marks capture muted. Call on the owner outside script execution.
 * Status/activity callbacks can run synchronously. No bytes are retained on return.
 * RU: Заимствовать блок моно PCM S16 в порядке байтов машины с заданной частотой.
 * В frame.seconds передать время первого отсчёта по монотонным часам хоста.
 * Без метки время оценивается по моменту получения и числу отсчётов.
 * NULL отмечает остановку захвата. Вызывать у владельца вне сценария.
 * События состояния и активности могут вызываться синхронно. Буфер не сохраняется. */
FVM_API FVM_Result fvm_avm1_microphone_frame(FVM_Context *context, const FVM_MediaFrame *frame);


/* EN: Read the current registered source's script echo-suppression request.
 * This is a preference, not AEC availability. No source -> NOT_FOUND.
 * Invalid phase/out or no source leaves out unchanged; owner thread only.
 * RU: Прочитать запрос подавления эха скриптом для зарегистрированного источника.
 * Это предпочтение, а не доступность AEC. Нет источника -> NOT_FOUND.
 * Неверная фаза/out или нет источника — out неизменен; только владелец. */
FVM_API FVM_Result fvm_avm1_microphone_echo_requested(FVM_Context *context, int *out);


/* [GC:] EN: Deliver captured mono PCM as above with an optional borrowed,
 * already-played 4 kHz mono native-endian S16 reference, oldest first.
 * Count 0 means no reference; positive count needs a nonnull buffer and frame.
 * Oversized or inconsistent reference is rejected before capture mutation.
 * Neither input is retained. Uses the existing bounded software suppressor
 * only when requested. Not full-duplex adaptive AEC and no device access.
 * RU: Передать захват моно PCM как выше с необязательным заимствованным уже
 * проигранным моно S16 4 кГц, сначала старые отсчёты, порядок байтов машины.
 * Count 0 — нет опоры; положительное число требует буфер и frame.
 * Неверная опора отклоняется до изменений захвата. Буферы не сохраняются.
 * Используется существующее ограниченное программное подавление по запросу.
 * Это не полнодуплексный адаптивный AEC; без доступа к устройству. */
FVM_API FVM_Result fvm_avm1_microphone_frame_with_reference(FVM_Context *context,
    const FVM_MediaFrame *frame, const short *reference, size_t count);

#ifdef __cplusplus
}
#endif
#endif
