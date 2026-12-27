/* Copyright (c) 2026 bhgv
 * EN: Adapt the common finite float result to owner-local BitmapData.
 * RU: Связать общий конечный float-результат с BitmapData владельца.
 */
#ifndef FVM_AVM2_SHADER_JOB_BITMAP_HPP
#define FVM_AVM2_SHADER_JOB_BITMAP_HPP
#include "byte_array.hpp"
#include "../standard/bitmap_state.hpp"

namespace fvm_avm2
{

/* [GC:] EN: Stage RGBA8 and round through the existing bitmap alpha policy.
 * The caller roots target. No pixel publication on conversion/work failure.
 * RU: Подготовить RGBA8 и округлить по существующим правилам альфы растра.
 * Вызывающий удерживает target. При ошибке преобразования/бюджета записи нет. */
FVM_Result publish_shader_bitmap(FVM_Object &target, FVM_BitmapState &bitmap,
    FVM_ExecutionWorkScope &work, const fvm_detail::vector<float> &output,
    unsigned int channels);
}
#endif
