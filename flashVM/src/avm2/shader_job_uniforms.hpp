/* Copyright (c) 2026 bhgv
 * EN: Collect rooted ShaderData uniforms for the shared C plan.
 * RU: Собрать удержанные параметры ShaderData для общего C-плана.
 */
#ifndef FVM_AVM2_SHADER_JOB_UNIFORMS_HPP
#define FVM_AVM2_SHADER_JOB_UNIFORMS_HPP
#include "byte_array.hpp"
#include "flashvm/pbj_grid.h"
#include "flashvm/pbj_info.h"

namespace fvm_avm2
{

/* EN: Return the ordered numeric cell count for a PBJ type (zero if unsupported).
 * RU: Вернуть число упорядоченных числовых ячеек типа PBJ (ноль при неподдержке). */
size_t shader_uniform_width(FVM_PbjType type);


/* [GC:] EN: Flatten finite numeric uniforms, including optional coordinates.
 * RU: Развернуть конечные числовые параметры, включая необязательные координаты. */
FVM_Result gather_shader_uniforms(FVM_Object &data, const FVM_Pbj *program,
    const FVM_PbjFloatInfo &info, FVM_ExecutionWorkScope &work,
    FVM_PbjFloatGrid &grid, double *cells);
}
#endif
