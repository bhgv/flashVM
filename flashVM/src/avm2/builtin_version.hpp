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
    return id == NativeMouseCursor || id == NativeGraphicsShaderFill || (id >= NativeShader && id <= NativeShaderFilter) || id == NativeTextLine || (id >= NativeFontMetrics && id <= NativeTextBlock) || (id >= NativeFontDescription && id <= NativeGraphicElement) || id == NativeSampleDataEvent || id == NativeShaderEvent || vector_class_id(id) || id == NativeProjection || id == NativeUtils3D ||
        id == NativeVector3D || id == NativeMatrix3D || id == NativeOrientation3D ||
        swf10_option_class(id) || (id >= NativeGraphicsPath && id <= NativeIGraphicsFill) ||
        (id >= NativeGraphicsBitmapFill && id <= NativeIGraphicsStroke);
}


/* EN: Effective names follow the declaring container's ceiling, not the
 * root's version. SWF 10 AUTO still means FP10.0; newer names opt in to
 * 10.1 there. SWF 11, 12, 13 identify FP10.2, FP10.3, FP11.0 respectively.
 * RU: Имена ограничены версией контейнера объявления, а не корня.
 * Для SWF 10 AUTO по-прежнему означает FP10.0; 10.1 выбирается явно.
 * SWF 11, 12, 13 соответствуют FP10.2, FP10.3, FP11.0. */
inline FVM_AVM2ApiProfile native_api_level(unsigned int version, FVM_AVM2ApiProfile profile)
{
    if (version < FVM_SWF_VERSION_10)
    {
        return FVM_AVM2_API_FP9;
    }
    const FVM_AVM2ApiProfile ceiling = version >= FVM_SWF_VERSION_13 ?
        FVM_AVM2_API_FP11_0 : version >= FVM_SWF_VERSION_12 ?
        FVM_AVM2_API_FP10_3 : version == FVM_SWF_VERSION_11 ?
        FVM_AVM2_API_FP10_2 : FVM_AVM2_API_FP10_1;
    if (profile == FVM_AVM2_API_AUTO)
    {
        return version == FVM_SWF_VERSION_10 ? FVM_AVM2_API_FP10_0 : ceiling;
    }
    return profile < ceiling ? profile : ceiling;
}


/* EN: One shared gate for static and dynamic native-name resolution.
 * RU: Единый допуск статического и динамического разрешения нативных имён. */
inline bool native_version_allowed(GlobalNative id, unsigned int version, FVM_AVM2ApiProfile profile)
{
    const FVM_AVM2ApiProfile level = native_api_level(version, profile);
    if (id == NativeOutputProgressEvent || id == NativeStage3D || id == NativeContext3D ||
        id == NativeVectorStage3D || id == NativeContext3DRenderMode ||
        id == NativeVertexBuffer3D || id == NativeIndexBuffer3D || id == NativeProgram3D ||
        id == NativeContext3DProgramType || id == NativeContext3DVertexBufferFormat || id == NativeContext3DTriangleFace || id == NativeContext3DCompareMode || id == NativeContext3DClearMask || id == NativeContext3DStencilAction || id == NativeContext3DBlendFactor ||
        (id >= NativeTextureBase && id <= NativeContext3DTextureFormat))
    {
        return level >= FVM_AVM2_API_FP11_0;
    }
    if (id == NativeMicrophoneEnhancedOptions || id == NativeMicrophoneEnhancedMode)
    {
        return level >= FVM_AVM2_API_FP10_3;
    }
    if (id == NativeMouseCursorData || id == NativeStageVideoAvailabilityEvent ||
        id == NativeStageVideoEvent || id == NativeStageVideoAvailability ||
        id == NativeStageVideo || id == NativeVectorStageVideo)
    {
        return level >= FVM_AVM2_API_FP10_2;
    }
    if (id == NativeTouchEvent || id == NativeMultitouch || id == NativeMultitouchInputMode ||
        id == NativeGestureEvent || id == NativeGesturePhase ||
        id == NativeTransformGestureEvent || id == NativePressAndTapGestureEvent)
    {
        return level >= FVM_AVM2_API_FP10_1;
    }
    return level >= FVM_AVM2_API_FP10_0 || !swf10_native(id);
}
}
#endif
