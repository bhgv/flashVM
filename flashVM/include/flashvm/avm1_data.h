/* Copyright (c) 2026 bhgv
 * EN: Owner-thread transport bridge for ActionScript XML and LoadVars requests.
 * RU: Интерфейс транспорта XML и LoadVars для потока-владельца ActionScript.
 */
#ifndef FLASHVM_AVM1_DATA_H
#define FLASHVM_AVM1_DATA_H /* C89 AVM1 data request declarations. */
#include "value.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_AVM1_DATA_PROGRESS 0U /* Update received byte count while a request is pending. */
#define FVM_AVM1_DATA_COMPLETE 1U /* Deliver a successful counted text body, including an empty body. */
#define FVM_AVM1_DATA_FAILED 2U   /* Deliver undefined to the destination's onData handler. */

/* [GC:] EN: Accept a queued GET on the owner thread. Copy url and pin the borrowed destination
 * before retaining either. Keep serial and pass it to fvm_avm1_data_update after the callback returns.
 * RU: Принять GET в очередь потока-владельца. Для удержания скопировать url и закрепить destination.
 * Сохранить serial и передать его fvm_avm1_data_update после выхода из callback. */
typedef FVM_Result (*FVM_AVM1DataRequest)(FVM_Context *, FVM_Object *, const char *, size_t, unsigned long, void *);


/* EN: Set a context's GET request sink, borrowing userdata until replaced. Null disables requests.
 * Call on the owner thread. Does not cancel previously queued requests.
 * RU: Назначить получатель GET, userdata заимствуется до замены. Null отключает новые запросы.
 * Вызывать из потока-владельца. Ранее принятые запросы сохраняются. */
FVM_API FVM_Result fvm_avm1_set_data_request(FVM_Context *, FVM_AVM1DataRequest, void *);


/* [GC:] EN: Update a pinned destination and serial at an owner-thread safe point. For COMPLETE,
 * bytes and size specify the borrowed UTF-8 body. For PROGRESS/FAILED, bytes is null and size
 * is the received count. Stale or completed serials return FVM_NOT_FOUND without calling script.
 * RU: Обновить закреплённый destination и serial из потока-владельца вне callback транспорта.
 * Для COMPLETE bytes и size задают заимствованное тело UTF-8. Для PROGRESS/FAILED bytes равен
 * null, size задаёт число принятых байтов. Просроченный serial возвращает FVM_NOT_FOUND. */
FVM_API FVM_Result fvm_avm1_data_update(FVM_Context *, FVM_Object *, unsigned long, unsigned int, const void *, size_t);
#ifdef __cplusplus
}
#endif
#endif
