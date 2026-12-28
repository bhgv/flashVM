/* Copyright (c) 2026 bhgv
 * EN: One local bulk stream with two independently driven UniBus endpoints.
 * RU: Один локальный поток данных с двумя независимо обслуживаемыми концами UniBus.
 */
#ifndef STYXRPC_BULK_FIFO_H
#define STYXRPC_BULK_FIFO_H
#include "styxrpc/bulk_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct StyxRpcBulkFifo StyxRpcBulkFifo; /* One owned endpoint. / Один собственный конец. */


/* EN: Authorize an exact ID and byte count. Return 1 and two owned endpoints.
 * The sender and receiver outputs must be distinct. On failure leave them intact.
 * RU: Разрешить точный ID и число байтов. Вернуть 1 и два собственных конца.
 * Выходы sender и receiver должны различаться. При ошибке их значения сохраняются. */
int styxrpc_bulk_fifo_create(uint64_t id, uint64_t length,
    StyxRpcBulkFifo **sender, StyxRpcBulkFifo **receiver);


/* EN: Drive control on the bound port's owner thread. MORE means active,
 * OK means finished, INVALID means failed or cancelled. A full control
 * queue keeps the next record pending for a subsequent step.
 * RU: Обслужить управление в потоке владельца порта. MORE означает активный
 * обмен, OK завершение, INVALID сбой или отмену. При полной очереди запись
 * остаётся до следующего вызова. */
StyxRpcStatus styxrpc_bulk_fifo_step(StyxRpcBulkFifo *, struct StyxRpcMessagePort *);


/* EN: Register as the UniBus receive callback with the local endpoint as context.
 * Applies one record and steps the local control state. Return 0 for invalid input.
 * RU: Зарегистрировать колбэком UniBus с местным концом в context. Применить
 * одну запись и обновить управление. Вернуть 0 при недопустимой записи. */
int styxrpc_bulk_fifo_control_recv(struct StyxRpcMessagePort *, void *context,
    const void *payload, size_t size);


/* EN: Move a nonblocking prefix on the separate carrier. OK publishes the
 * actual prefix in used, including zero at the declared end. MORE means
 * no space, no data or acceptance pending. INVALID means failure or a
 * wrong endpoint. An I/O worker may call this while the port owner steps.
 * RU: Неблокирующе передать префикс через отдельный носитель. OK записывает
 * длину в used, в том числе ноль на объявленном конце. MORE означает отсутствие
 * места, данных или подтверждения. INVALID означает отказ либо неправильный
 * конец. Работник может вызывать во время обслуживания управляющего порта. */
StyxRpcStatus styxrpc_bulk_fifo_send(StyxRpcBulkFifo *, const void *bytes, size_t size, size_t *used);
StyxRpcStatus styxrpc_bulk_fifo_recv(StyxRpcBulkFifo *, void *bytes, size_t size, size_t *used);


/* EN: Wait on the accepted data endpoint, outside the UniBus owner's thread.
 * timeout_ms is -1 for cancellation-aware indefinite wait, or a millisecond
 * budget. Return OK on readiness, MORE on timeout or before ACCEPT, INVALID
 * on failure or cancellation.
 * RU: Ждать готовности принятого конца вне потока владельца UniBus.
 * timeout_ms равен -1 для ожидания до готовности или отмены либо задаёт
 * миллисекунды. OK при готовности, MORE при тайм-ауте или до ACCEPT,
 * INVALID при сбое либо отмене. */
StyxRpcStatus styxrpc_bulk_fifo_wait(StyxRpcBulkFifo *, int timeout_ms);


/* EN: Cancel local data I/O immediately. Stepping on the port owner queues
 * ABORT if the offer was exchanged. Completed transfers are unaffected.
 * RU: Сразу отменить местный ввод-вывод. При следующем обслуживании порта
 * отправить ABORT, если уже был обмен предложением. Завершённый обмен не меняется. */
void styxrpc_bulk_fifo_cancel(StyxRpcBulkFifo *);


/* EN: Consume the endpoint after its callbacks and data worker have retired.
 * Call on control loss as well. A live peer observes failure on its next step.
 * RU: Освободить конец после выхода его колбэков и работника. Вызывать также
 * при потере управления. Живая пара узнает о сбое при следующем обслуживании. */
void styxrpc_bulk_fifo_close(StyxRpcBulkFifo *);

#ifdef __cplusplus
}
#endif
#endif
