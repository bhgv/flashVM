/* Copyright (c) 2026 bhgv
 * [GC:] EN: Finite ShaderFilter application to an owner-local BitmapData.
 * RU: Конечное применение ShaderFilter к BitmapData владельца.
 */
#ifndef FVM_AVM2_SHADER_FILTER_BITMAP_HPP
#define FVM_AVM2_SHADER_FILTER_BITMAP_HPP
#include "shader_filter.hpp"

namespace fvm_avm2
{

/* [GC:] EN: Apply a zero-origin, zero-extension filter through the shared
 * grid and translated/clipped output staging. All operands are rooted.
 * RU: Применить фильтр с нулевым origin без расширений через общую сетку
 * и подготовку сдвинутого/обрезанного выхода. Все операнды удерживаются. */
FVM_Result apply_shader_filter(FVM_Object &target, const FVM_Value *args, FVM_Value &out);
}
#endif
