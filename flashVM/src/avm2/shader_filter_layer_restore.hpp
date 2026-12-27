/* Copyright (c) 2026 bhgv
 * EN: Internal ShaderFilter getter input reconstruction on the owner thread.
 * RU: Внутреннее восстановление входов getter ShaderFilter в потоке владельца.
 */
#ifndef FVM_AVM2_SHADER_FILTER_LAYER_RESTORE_HPP
#define FVM_AVM2_SHADER_FILTER_LAYER_RESTORE_HPP
#include "../render/display_effects.hpp"
#include "../core/execution_work_scope.hpp"


namespace fvm_avm2
{
/* [GC:] EN: Fill new data's uniform arrays from the borrowed wire program and
 * spec. work is the caller's active owner budget; return without publishing
 * a ShaderFilter on failure.
 * RU: Заполнить массивы параметров новых data из заимствованных program и
 * spec. work — активный бюджет владельца; при отказе не публиковать фильтр. */
FVM_Result restore_uniforms(FVM_Object &data, const FVM_Pbj *program,
    const FVM_DisplayFilter &spec, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Recreate secondary texture descriptors in new data; program and
 * spec are borrowed, work accounts owner-local traversal and copied cells.
 * RU: Воссоздать вторичные текстуры в новых data; program и spec
 * заимствуются, work учитывает обход владельца и копируемые ячейки. */
FVM_Result restore_textures(FVM_Object &data, const FVM_Pbj *program,
    const FVM_DisplayFilter &spec, FVM_ExecutionWorkScope &work);
}
#endif
