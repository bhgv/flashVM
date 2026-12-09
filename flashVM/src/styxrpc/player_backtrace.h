/* Copyright (c) 2026 bhgv
 * EN: Report copied ActionScript failures from either kind of player context.
 * RU: Выводить снимки ошибок ActionScript из контекстов плеера.
 */
#ifndef FVM_STYXRPC_PLAYER_BACKTRACE_H
#define FVM_STYXRPC_PLAYER_BACKTRACE_H /* Private terminal diagnostics of the stock player. */
#include "flashvm/flashvm.h"


/* EN: Print and clear the pending report on context's thread. worker is its
 * process-local identity, or zero for the main player. entry optionally names
 * the worker's entry at launch. Writes one stderr block.
 * RU: Напечатать и очистить отчёт в потоке context. worker — локальный номер
 * контекста в процессе либо ноль для главного плеера. entry — необязательное
 * имя функции запуска задачи. Пишет в stderr одним блоком. */
void fvm_styxrpc_player_backtrace(FVM_Context *context, unsigned long worker, const char *entry);

#endif
