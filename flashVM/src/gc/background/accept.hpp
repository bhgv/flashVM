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
#endif
