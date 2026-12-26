/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode a native gradient record without VM callback reentry.
 * RU: Декодировать нативную запись градиента без повторного входа в VM.
 */
#ifndef FVM_GRAPHICS_GRADIENT_DATA_HPP
#define FVM_GRAPHICS_GRADIENT_DATA_HPP
#include "../core/execution_work_scope.hpp"


/* [GC:] EN: Read the live fields of record, already identified as a same-context
 * GraphicsGradientFill; copy its own numeric Array entries and matrix.
 * Work charges each decoded element against remaining and the shared scope.
 * Data is private staged drawing state. Stroke selects the line paint slot.
 * Return a status without executing ActionScript or publishing source edges.
 * RU: Прочитать живые поля record, уже распознанной как GraphicsGradientFill
 * того же context; скопировать собственные числовые элементы Array и матрицу.
 * work списывает каждый элемент из remaining и общего бюджета. data —
 * временное закрытое состояние рисования; stroke выбирает стиль обводки.
 * Вернуть статус без ActionScript и публикации ссылок на источники. */
FVM_Result fvm_graphics_batch_gradient(FVM_Context *context, FVM_ExecutionWorkScope &work,
    FVM_Object &record, FVM_Object &data, size_t &remaining, bool stroke);
#endif
