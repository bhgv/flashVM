/* Copyright (c) 2026 bhgv
 * EN: Shared static and reflective version admission for native class names.
 * RU: Общий статический и рефлективный допуск имён нативных классов.
 */
#ifndef FVM_AVM2_BUILTIN_VERSION_HPP
#define FVM_AVM2_BUILTIN_VERSION_HPP
#include "../swf/air_profile.hpp"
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
    return id == NativeMouseCursor || id == NativeGraphicsShaderFill || (id >= NativeShader && id <= NativeShaderFilter) || id == NativeTextLine || (id >= NativeFontMetrics && id <= NativeTextBlock) || (id >= NativeFontDescription && id <= NativeGraphicElement) || id == NativeSampleDataEvent || id == NativeShaderEvent || vector_class_id(id) || id == NativeProjection || id == NativeUtils3D ||
        id == NativeVector3D || id == NativeMatrix3D || id == NativeOrientation3D ||
        swf10_option_class(id) || (id >= NativeGraphicsPath && id <= NativeIGraphicsFill) ||
        (id >= NativeGraphicsBitmapFill && id <= NativeIGraphicsStroke);
}


/* EN: Effective names follow the declaring container's ceiling, not the
 * root's version. SWF 10 AUTO still means FP10.0; newer names opt in to
 * 10.1 there. SWF 11/12 identify FP10.2/10.3, SWF 13..22 FP11.0..11.9, SWF23/24 FP12/13.
 * RU: Имена ограничены версией контейнера объявления, а не корня.
 * Для SWF 10 AUTO по-прежнему означает FP10.0; 10.1 выбирается явно.
 * SWF 11/12 соответствуют FP10.2/10.3, SWF 13..22 — FP11.0..11.9, SWF23/24 — FP12/13. */
inline FVM_AVM2ApiProfile native_api_level(unsigned int version, FVM_AVM2ApiProfile profile)
{
    if (version < FVM_SWF_VERSION_10)
    {
        return FVM_AVM2_API_FP9;
    }
    /* EN: Share only the existing Player surface, preserving the real movie header.
     * RU: Только реализованные API Player, с сохранением настоящей версии фильма. */
    if (fvm_air::retained(version))
    {
        version = FVM_SWF_VERSION_43;
    }
    switch (version)
    {
#define FVM_AS3_SWF_LEVEL(swf, automatic, ceiling) \
    case swf: return static_cast<FVM_AVM2ApiProfile>(profile == FVM_AVM2_API_AUTO ? automatic : \
        profile < ceiling ? profile : ceiling);
#include "../../../common/as3profile/swf_levels.inc"
#undef FVM_AS3_SWF_LEVEL
    default:
        return profile == FVM_AVM2_API_AUTO || profile > FVM_AVM2_API_FP11_0 ?
                FVM_AVM2_API_FP11_0 : profile;
    }
}


/* EN: One shared gate for static and dynamic native-name resolution.
 * RU: Единый допуск статического и динамического разрешения нативных имён. */
inline bool native_version_allowed(GlobalNative id, unsigned int version, FVM_AVM2ApiProfile profile)
{
    if (id == NativeExtensionInfo)
    {
        return version >= fvm_air::Air50Header && fvm_air::retained(version);
    }
    if (id == NativePermissionStatus || id == NativePermissionEvent || id == NativeExtensionContext)
    {
        return fvm_air::retained(version);
    }
    const FVM_AVM2ApiProfile level = native_api_level(version, profile);
    switch (id)
    {
#define FVM_AS3_NATIVE_LEVEL(id, name, first) case id: return level >= first;
#include "../../../common/as3profile/native_names.inc"
#undef FVM_AS3_NATIVE_LEVEL
    default: return true;
    }
}
}
#endif
