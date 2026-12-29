/* Copyright (c) 2026 bhgv
 * EN: Host-approved playback device selection. RU: Выбор устройства вывода с разрешения хоста.
 */
#ifndef FLASHVM_AUDIO_OUTPUT_H
#define FLASHVM_AUDIO_OUTPUT_H /* C89 ABI / Интерфейс C89. */
#include "flashvm.h"
#ifdef __cplusplus
extern "C" {
#endif

#define FVM_AUDIO_OUTPUT_MAX_DEVICES 256U /* Slots per context / Устройств на контекст. */
#define FVM_AUDIO_OUTPUT_NAME_BYTES 1024U /* UTF-8 bytes before NUL / Байт UTF-8 до нуля. */

/* EN: On the owner thread, approve and switch to the current zero-based slot.
 * Return FVM_OK only after success. No reentry. userdata is borrowed.
 * RU: В потоке владельца разрешить и выполнить переход на индекс от нуля.
 * FVM_OK только после успеха. Без повторного входа. userdata заимствован. */
typedef FVM_Result (*FVM_AudioOutputSelect)(void *userdata, unsigned int index);


/* [GC:] EN: Publish a copied list of visible UTF-8 labels on the idle owner thread.
 * selected must index names, or be -1 for an empty list. A null callback disables
 * selection. The host retains userdata until replacement or VM teardown. Changed
 * snapshots dispatch deviceChange to an existing manager after publication.
 * RU: На свободном потоке владельца опубликовать копию видимых имён UTF-8.
 * selected индексирует names либо равен -1 для пустого списка. Без обработчика
 * выбор выключен. Хост хранит userdata до замены или закрытия VM. После изменения
 * существующий диспетчер получает deviceChange с уже обновлёнными данными. */
FVM_API FVM_Result fvm_audio_output_configure(FVM_Context *context, unsigned int count,
    const char *const *names, int selected, FVM_AudioOutputSelect select_device, void *userdata);

#ifdef __cplusplus
}
#endif
#endif
