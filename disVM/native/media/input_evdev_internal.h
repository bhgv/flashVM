/* Copyright (c) 2026 bhgv
 * EN: Private Linux record mapper and pollable capture state shared with tests.
 * RU: Внутреннее преобразование Linux записей и состояние захвата для тестов.
 */
#ifndef DVM_MEDIA_INPUT_EVDEV_INTERNAL_H
#define DVM_MEDIA_INPUT_EVDEV_INTERNAL_H
#include "input_evdev.h"
#include <linux/input.h>
#include <stdint.h>

#define DVM_EVDEV_BATCH 2U /* At most motion followed by one transition. */
#define DVM_EVDEV_POLL_MS 10 /* Maximum idle wait between cancellation checks. */


typedef struct DvmEvdevSource
{
    unsigned char held[KEY_MAX + 1U]; /* Native held keys/buttons since admission. */
    int64_t dx; /* Uncommitted X delta in fixed units. */
    int64_t dy; /* Uncommitted Y delta in fixed units. */
    int wheel_fraction; /* Signed remainder of high-resolution conversion /120. */
    int highres; /* Ignore the legacy wheel duplicate if this capability exists. */
} DvmEvdevSource;


typedef struct DvmEvdevMapper
{
    DvmEvdevSource sources[DVM_EVDEV_MAX_DEVICES]; /* Per-device ownership. */
    unsigned counts[256]; /* Aggregate virtual slot holds, including buttons 1..3. */
    unsigned count; /* Number of configured sources. */
    int32_t x; /* Last committed stage X in fixed units. */
    int32_t y; /* Last committed stage Y in fixed units. */
    int32_t max_x; /* Maximum valid stage X. */
    int32_t max_y; /* Maximum valid stage Y. */
    unsigned flags; /* Stream-local Caps/Num flags. */
} DvmEvdevMapper;


typedef struct DvmEvdevCapture
{
    DvmEvdevMapper mapper; /* One fresh mapper per data fid. */
    int fd[DVM_EVDEV_MAX_DEVICES]; /* Owned nonblocking descriptors. */
    unsigned next; /* Round-robin position across ready devices. */
    StyxRpcInputEvent batch[DVM_EVDEV_BATCH]; /* Pending normalized records. */
    unsigned head; /* Next pending record. */
    unsigned count; /* Total valid records in batch. */
    int failed; /* Terminal capture state. */
} DvmEvdevCapture;


/* EN: Map a Linux code to a Flash slot, or zero for unsupported keys.
 * RU: Преобразовать Linux код в слот Flash, 0 для неподдерживаемой клавиши. */
unsigned dvm_evdev_key(unsigned code);


/* EN: Derive US polling ASCII from virtual code and mapper state, no text/IME.
 * RU: Вывести US ASCII для опроса по виртуальному коду и состоянию, без текста/IME. */
unsigned dvm_evdev_ascii(const DvmEvdevMapper *mapper, unsigned code);


/* EN: Initialize fresh mapper; caller validated extent and number of devices.
 * RU: Инициализировать чистое состояние; число и размер проверены вызывающим. */
void dvm_evdev_mapper_init(DvmEvdevMapper *mapper, unsigned count, unsigned width, unsigned height);


/* EN: Consume one complete native record; return 0..2 output records, or -1
 * on synchronization loss/invalid arithmetic. Caller must retire on -1.
 * All state is capture-worker owned; no native handles or VM access here.
 * RU: Потребить нативную запись; 0..2 выходных записи или -1 при потере
 * синхронизации/ошибке арифметики. При -1 завершить поток. Состояние worker. */
int dvm_evdev_translate(DvmEvdevMapper *mapper, unsigned device, const struct input_event *native,
    StyxRpcInputEvent out[DVM_EVDEV_BATCH]);


/* EN: Fill one record through poll/read/mapper, cancellation-aware, zero on
 * terminal failure. Borrow handle/callback. No blocking on a VM owner.
 * RU: Заполнить запись через poll/read/mapper, учитывая отмену; 0 при ошибке.
 * Handle/callback заимствованы. Не блокировать владельца VM. */
int dvm_evdev_capture_recv(void *handle, StyxRpcInputEvent *event, DvmInputCancel cancel, void *state);


/* EN: Close owned capture descriptors and release capture after last read.
 * RU: Закрыть собственные дескрипторы, освободить после последнего чтения. */
void dvm_evdev_capture_close(void *handle);

#endif
