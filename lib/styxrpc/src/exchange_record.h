/* Copyright (c) 2026 bhgv
 * EN: Convert the standard mailbox scalar payloads at the unified wire boundary.
 * RU: Преобразовывать штатные скаляры почтового ящика на границе единого формата.
 */
#ifndef STYXRPC_EXCHANGE_RECORD_H
#define STYXRPC_EXCHANGE_RECORD_H
#include "styxrpc/exchange.h"

/* EN: Validate and copy one unified record into a native exchange mailbox.
 * RU: Проверить и скопировать единую запись в нативную очередь обмена. */
int styxrpc_exchange_accept(StyxRpcExchange *exchange, const void *bytes, size_t size);

/* EN: Create an exchange with explicit receive budgets, or return NULL.
 * RU: Создать очередь с явным бюджетом приёма либо вернуть NULL. */
StyxRpcExchange *styxrpc_exchange_create_bounded(size_t bytes, size_t records);

/* EN: Report saturation of either caller-selected receive watermark.
 * RU: Сообщить о достижении одного из заданных порогов приёма. */
int styxrpc_exchange_high(const StyxRpcExchange *exchange, size_t bytes, size_t records);
#include "flashvm/sunified.h"


/* EN: Frame one legacy mailbox kind in the unified profile. Output stays unchanged on failure.
 * RU: Обрамить вид сообщения в едином профиле. При отказе выход не меняется. */
FVM_SResult styxrpc_exchange_pack_record(StyxRpcExchangeKind kind, const void *data, size_t size,
    void *wire, size_t capacity, size_t *used);


/* EN: Project a verified record onto the mailbox's native scalar conventions.
 * Non-scalar and unknown tags borrow the whole record. Returns zero for bad scalar data.
 * RU: Выдать скаляры в нативном виде. Остальные теги заимствуют всю запись.
 * Ноль означает неверный скаляр. */
int styxrpc_exchange_record_value(const FVM_SUnified *view, unsigned char *scratch, size_t capacity,
    StyxRpcExchangeKind *kind, const void **data, size_t *size);

#endif
