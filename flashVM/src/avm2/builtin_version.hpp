/* Copyright (c) 2026 bhgv
 * EN: Shared static and reflective version admission for native class names.
 * RU: Общий статический и рефлективный допуск имён нативных классов.
 */
#ifndef FVM_AVM2_BUILTIN_VERSION_HPP
#define FVM_AVM2_BUILTIN_VERSION_HPP
#include "vector_types.hpp"
#include "flashvm/avm2_api_profile.h"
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


/* EN: Resolve the name catalogue without admitting a newer container.
 * Both FP10.0 and FP10.1 use SWF 10. Until the 10.1 catalogue is introduced,
 * AUTO deliberately remains FP10.0. SWF 9 never inherits the later names.
 * RU: Определить каталог имён, не допуская более новый контейнер.
 * FP10.0 и FP10.1 используют SWF 10. До появления каталога 10.1
 * AUTO намеренно остаётся FP10.0. SWF 9 не наследует поздние имена. */
inline FVM_AVM2ApiProfile native_api_level(unsigned int version, FVM_AVM2ApiProfile profile)
{
    if (version < FVM_SWF_VERSION_10 || profile == FVM_AVM2_API_FP9)
    {
        return FVM_AVM2_API_FP9;
    }
    return profile == FVM_AVM2_API_FP10_1 ? FVM_AVM2_API_FP10_1 : FVM_AVM2_API_FP10_0;
}


/* EN: One shared gate for static and dynamic native-name resolution.
 * RU: Единый допуск статического и динамического разрешения нативных имён. */
inline bool native_version_allowed(GlobalNative id, unsigned int version, FVM_AVM2ApiProfile profile)
{
    return native_api_level(version, profile) >= FVM_AVM2_API_FP10_0 || !swf10_native(id);
}
}
#endif
