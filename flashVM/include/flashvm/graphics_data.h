/* Copyright (c) 2026 bhgv
 * EN: Shared transactional drawing of a typed AVM2 graphics-data list.
 * RU: Общее транзакционное рисование типизированного списка AVM2 graphics-data.
 */
#ifndef FLASHVM_GRAPHICS_DATA_H
#define FLASHVM_GRAPHICS_DATA_H
#include "flashvm/graphics_mesh.h"
#include "flashvm/graphics_path.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define FVM_GRAPHICS_DATA_MAX_RECORDS 4096UL /* Maximum records / Максимум записей. */
#define FVM_GRAPHICS_DATA_MAX_VALUES 1048576UL /* Maximum decoded values / Максимум значений. */

/* [GC:] EN: Borrow an exact same-context Vector.<IGraphicsData> for SWF 10+.
 * Accept native path, triangle path, solid/bitmap/gradient/shader fill, stroke and end-fill records.
 * Null elements and inconsistent operands fail; absent path vectors are empty.
 * Snapshot decoded geometry, preserve the current clip's state and path
 * identities, and publish the entire list only on success. No script runs.
 * RU: Заимствовать точный Vector.<IGraphicsData> того же контекста, SWF 10+.
 * Допускаются нативные path, triangle path, solid/bitmap/gradient/shader fill, stroke и end-fill.
 * Null-элементы и несогласованные операнды — ошибка; отсутствующие
 * векторы пути пусты. Копировать декодированную геометрию, сохранять
 * идентичность состояния и путей клипа, публиковать список только при
 * полном успехе. Скрипт не выполняется. */
FVM_API FVM_Result fvm_graphics_clip_draw_data(FVM_Context *context, FVM_Object *clip,
    FVM_Object *records, unsigned int swf_version);

#ifdef __cplusplus
}
#endif
#endif
