/* Copyright (c) 2026 bhgv
 * EN: Shared static and reflective version admission for native class names.
 * RU: Общий статический и рефлективный допуск имён нативных классов.
 */
#ifndef FVM_AVM2_BUILTIN_VERSION_HPP
#define FVM_AVM2_BUILTIN_VERSION_HPP
#include "vector_types.hpp"
#include "../swf/format_constants.h"

namespace fvm_avm2
{

/* EN: Existing SWF 10 geometry and typed vectors plus the Graphics selectors.
 * RU: Существующая геометрия SWF 10, типизированные векторы и селекторы Graphics. */
inline bool swf10_native(GlobalNative id)
{
    return vector_class_id(id) || id == NativeProjection || id == NativeUtils3D ||
        id == NativeVector3D || id == NativeMatrix3D || id == NativeOrientation3D ||
        id == NativeGraphicsPathCommand || id == NativeGraphicsPathWinding ||
        id == NativeTriangleCulling || (id >= NativeGraphicsPath && id <= NativeIGraphicsFill) ||
        (id >= NativeGraphicsBitmapFill && id <= NativeGraphicsGradientFill);
}


/* EN: Use the calling movie's SWF level; no host API/SDK claim.
 * RU: Использовать уровень SWF вызывающего ролика, без заявки на API хоста/SDK. */
inline bool native_version_allowed(GlobalNative id, unsigned int version)
{
    return version >= FVM_SWF_VERSION_10 || !swf10_native(id);
}
}
#endif
