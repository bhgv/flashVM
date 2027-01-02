/* Copyright (c) 2026 bhgv
 * [GC:] EN: Accept a completed job at a heap-owner safe point.
 * RU: Принимать готовое задание в безопасной точке владельца кучи.
 */
#ifndef FVM_GC_BACKGROUND_ACCEPT_HPP
#define FVM_GC_BACKGROUND_ACCEPT_HPP /* One ownership transfer for each finished job. */
#include "flashvm/flashvm.h"

struct FVM_GCGraph; /* Completed worker job, now owned by the caller. */


/* [GC:] EN: Consume graph and accept its result in context. A current
 * certificate can install prepared tables without traversing live values.
 * RU: Принять результат graph в context и освободить задание. Действующий
 * допуск позволяет установить готовые таблицы без обхода значений. */
FVM_Result fvm_gc_commit_snapshot(FVM_Context *context, FVM_GCGraph *graph, bool certified);
/* [GC:] EN: Trace a full manual snapshot and wait for accepted storage to be
 * released. The caller has stopped automatic work and reserved fallback batch.
 * RU: Обойти полный ручной снимок и дождаться освобождения принятой памяти.
 * Вызывающий остановил автоматическую сборку и зарезервировал пакет. */
struct FVM_GCRetirement;
FVM_Result fvm_gc_commit_manual(FVM_Context *context, FVM_GCRetirement *batch, unsigned long *reclaimed);
#endif
