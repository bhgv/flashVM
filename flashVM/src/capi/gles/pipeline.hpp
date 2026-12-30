/* Copyright (c) 2026 bhgv
 * EN: Map validated FlashVM raster state to a private GLES context.
 * RU: Перенос проверенного состояния растеризатора FlashVM в закрытый контекст GLES.
 */
#ifndef FVM_GLES_PIPELINE_HPP
#define FVM_GLES_PIPELINE_HPP
#include "target.hpp"


/* EN: True if the validated stencil state may change a stored byte.
 * RU: Возвращает true, если проверенное состояние допускает запись байта. */
bool fvm_gles_writes_stencil(const FVM_GraphicsStencilState &stencil);


/* EN: Apply borrowed target state using the current gl dispatch. False on
 * unsupported semantics or GL errors. Leaves target unchanged on all paths.
 * RU: Установить состояние target через текущую таблицу gl. При несовместимой
 * семантике или ошибке GL вернуть false. Данные target остаются неизменными. */
bool fvm_gles_pipeline(const FvmGl *gl, const FvmDrawTarget *target);

#endif
