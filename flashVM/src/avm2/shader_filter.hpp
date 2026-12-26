/* Copyright (c) 2026 bhgv
 * [GC:] EN: Managed ShaderFilter descriptor and bitmap bounds adapter.
 * RU: Управляемый дескриптор ShaderFilter и адаптер границ растра.
 */
#ifndef FVM_AVM2_SHADER_FILTER_HPP
#define FVM_AVM2_SHADER_FILTER_HPP
#include "native_library.hpp"
#include "flashvm/pbj_filter.h"

namespace fvm_avm2
{

/* EN: Fixed names and native method arity. / RU: Фиксированные имена и арность. */
bool shader_filter_property(const FVM_Value &name);
size_t shader_filter_arity(const FVM_Value &name);

/* [GC:] EN: Create, read and write owner-local managed descriptor fields.
 * RU: Создать, прочитать и записать управляемые поля дескриптора владельца. */
FVM_Result construct_shader_filter(FVM_Context *context, size_t count,
    const FVM_Value *args, FVM_Value &out);
FVM_Result read_shader_filter(FVM_Object &filter, const FVM_Value &name, FVM_Value &out);
FVM_Result write_shader_filter(FVM_Object &filter, const FVM_Value &name, const FVM_Value &value);
FVM_Result call_shader_filter(FVM_Object &filter, const FVM_Value &name, size_t count, FVM_Value &out);

/* EN: Copy extension values into a C descriptor.
 * RU: Скопировать расширения в C-дескриптор. */
void shader_filter_extensions(const FVM_Object &filter, FVM_PbjFilterExtensions &out);

/* [GC:] EN: Handle only ShaderFilter bitmap methods with rooted arguments.
 * RU: Обработать только растровые методы ShaderFilter с удержанными аргументами. */
FVM_Result shader_filter_bitmap_method(FVM_Object &bitmap, const FVM_Value &name,
    size_t count, const FVM_Value *args, FVM_Value &out);

/* [GC:] EN: Guard unsupported scene filters before changing the retained list.
 * RU: Отказать неподдерживаемым фильтрам сцены до изменения удержанного списка. */
FVM_Result shader_filter_display_write(FVM_Context *context, FVM_Object *clip,
    const FVM_Value &value);
}
#endif
