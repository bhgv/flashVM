/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-side snapshot publication used by the background collector.
 * RU: Публикация копии графа владельцем для фонового сборщика.
 */
#ifndef FVM_GC_CAPTURE_HPP
#define FVM_GC_CAPTURE_HPP /* Private owner snapshot interface. */
#include "work.hpp"


/* [GC:] EN: Allocate a snapshot retaining the immutable directory prefixes.
 * RU: Выделить снимок с удерживаемыми версиями каталогов. */
FVM_GCGraph *fvm_gc_create_snapshot(FVM_Context *context, bool exact);


/* [GC:] EN: Copy one slice from context into the unpublished graph. Finish by
 * copying active roots, or set more when another owner turn is required.
 * RU: Скопировать порцию из context в неопубликованный graph. В конце скопировать
 * активные корни либо установить more, если нужен ещё проход владельца. */
void fvm_gc_capture_slice(FVM_Context *context, FVM_GCGraph &graph, int *more);
/* [GC:] EN: Snapshot every reference and wait for worker classification.
 * Preserve the newborn tail and optionally previous marks for a remark.
 * Caller owns the returned graph, including on trace failure.
 * RU: Скопировать все ссылки и дождаться классификации потоком.
 * При повторе сохранить новые объекты и при необходимости прежние метки.
 * Граф принадлежит вызывающему также при ошибке обхода. */
FVM_GCGraph *fvm_gc_trace_manual(FVM_Context *context, bool replace, size_t newborn, bool preserve);
#endif
