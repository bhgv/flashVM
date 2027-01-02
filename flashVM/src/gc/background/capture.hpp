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
#endif
