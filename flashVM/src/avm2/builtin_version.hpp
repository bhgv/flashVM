/* Copyright (c) 2026 bhgv
 * EN: Shared static and reflective version admission for native class names.
 * RU: Общий статический и рефлективный допуск имён нативных классов.
 */
#ifndef FVM_AVM2_BUILTIN_VERSION_HPP
#define FVM_AVM2_BUILTIN_VERSION_HPP
#include "vector_types.hpp"
#include "display_options.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{

/* EN: SWF 10 geometry, typed vectors, Graphics and FTE selectors and audio events.
 * RU: Геометрия SWF 10, типизированные векторы, селекторы Graphics, FTE и аудиособытия. */
inline bool swf10_native(GlobalNative id)
{
    return id == NativeGraphicsShaderFill || (id >= NativeShader && id <= NativeShaderFilter) || id == NativeTextLine || (id >= NativeFontMetrics && id <= NativeTextBlock) || (id >= NativeFontDescription && id <= NativeGraphicElement) || id == NativeSampleDataEvent || id == NativeShaderEvent || vector_class_id(id) || id == NativeProjection || id == NativeUtils3D ||
        id == NativeVector3D || id == NativeMatrix3D || id == NativeOrientation3D ||
        swf10_option_class(id) || (id >= NativeGraphicsPath && id <= NativeIGraphicsFill) ||
        (id >= NativeGraphicsBitmapFill && id <= NativeIGraphicsStroke);
}


/* EN: Use the calling movie's SWF level; no host API/SDK claim.
 * RU: Использовать уровень SWF вызывающего ролика, без заявки на API хоста/SDK. */
inline bool native_version_allowed(GlobalNative id, unsigned int version)
{
    return version >= FVM_SWF_VERSION_10 || !swf10_native(id);
}
}
#endif
