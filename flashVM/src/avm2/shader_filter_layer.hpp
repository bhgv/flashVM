/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-local ShaderFilter conversion for the detached display layer.
 * RU: Преобразование ShaderFilter в независимый слой в потоке владельца.
 */
#ifndef FVM_AVM2_SHADER_FILTER_LAYER_HPP
#define FVM_AVM2_SHADER_FILTER_LAYER_HPP
#include "../render/display_effects.hpp"
#include "flashvm/value.h"

namespace fvm_avm2
{


/* [GC:] EN: Read a rooted ShaderFilter's private shader, not its public reference.
 * context is the owner, filter is borrowed, out is a fresh unpublished model.
 * NOT_FOUND means another class; semantic errors become AS exceptions. No VM
 * object is retained by out, and no display state is changed by this call.
 * RU: Прочитать закрытый шейдер удержанного ShaderFilter, а не публичную ссылку.
 * context — владелец, filter — заимствование, out — новая неопубликованная модель.
 * NOT_FOUND означает иной класс; семантические ошибки становятся исключениями AS.
 * out не удерживает объектов VM; вызов не меняет состояние сцены. */
FVM_Result read_shader_layer(FVM_Context *context, FVM_Object *filter, FVM_DisplayFilter &out);


/* [GC:] EN: Materialize a new, independently editable ShaderFilter from spec
 * in context. On success out is owner-local and must be rooted by the caller.
 * Recreate declared metadata and effective uniforms, not original object identity.
 * RU: Материализовать новый отдельно редактируемый ShaderFilter из spec
 * в context. При успехе out принадлежит владельцу и удерживается вызывающим.
 * Воссоздать объявленные метаданные и эффективные параметры, а не идентичность. */
FVM_Result make_shader_layer(FVM_Context *context, const FVM_DisplayFilter &spec, FVM_Object **out);
}
#endif
