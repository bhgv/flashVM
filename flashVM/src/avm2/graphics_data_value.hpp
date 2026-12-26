/* Copyright (c) 2026 bhgv
 * EN: Sealed managed records for SWF 10 TrianglePath, SolidFill, BitmapFill and EndFill.
 * RU: Фиксированные управляемые записи SWF 10 TrianglePath, SolidFill, BitmapFill и EndFill.
 */
#ifndef FVM_AVM2_GRAPHICS_DATA_VALUE_HPP
#define FVM_AVM2_GRAPHICS_DATA_VALUE_HPP
#include "native_library.hpp"

namespace fvm_avm2
{
inline bool graphics_data_object(GlobalNative id)
{
    return (id >= NativeGraphicsPath && id <= NativeGraphicsEndFill) || id == NativeGraphicsBitmapFill;
}

inline bool graphics_data_record(GlobalNative id)
{
    return (id >= NativeGraphicsTrianglePath && id <= NativeGraphicsEndFill) || id == NativeGraphicsBitmapFill;
}

/* EN: Recognize declared fields; read/write managed references without copying.
 * RU: Распознать объявленные поля; читать/писать управляемые ссылки без копирования. */
bool graphics_data_property(GlobalNative id, const FVM_Value &name);
FVM_Result read_graphics_data_field(FVM_Object &record, GlobalNative id, const FVM_Value &name, FVM_Value &out);
FVM_Result write_graphics_data_field(FVM_Object &record, GlobalNative id, const FVM_Value &name, const FVM_Value &value);
}
#endif
