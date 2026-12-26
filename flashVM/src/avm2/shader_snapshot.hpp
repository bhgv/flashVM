/* Copyright (c) 2026 bhgv
 * [GC:] EN: Private managed execution snapshot of a Shader assignment.
 * RU: Закрытый управляемый снимок исполнения при присваивании Shader.
 */
#ifndef FVM_AVM2_SHADER_SNAPSHOT_HPP
#define FVM_AVM2_SHADER_SNAPSHOT_HPP
#include "native_library.hpp"

namespace fvm_avm2
{

/* [GC:] EN: Capture program identity, parameter arrays and input bindings
 * from a rooted Shader. BitmapData and raw image objects are retained by
 * reference; their contents are snapshotted at execution.
 * RU: Снять программу, массивы параметров и привязки входов удержанного
 * Shader. Объекты BitmapData и сырых изображений удерживаются по ссылке;
 * их содержимое снимается при исполнении. */
FVM_Result snapshot_shader(FVM_Context *context, const FVM_Value &source, FVM_Value &out);
}
#endif
