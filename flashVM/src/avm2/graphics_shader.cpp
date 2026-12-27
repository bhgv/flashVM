/* Copyright (c) 2026 bhgv
 * [GC:] EN: AS3 typed entry for the common retained Shader drawing API.
 * RU: Типизированный вход AS3 общего API удерживаемых Shader-стилей.
 */
#include "activation.hpp"
#include "graphics.hpp"
#include "matrix.hpp"
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "flashvm/graphics_shader.h"


namespace fvm_avm2
{

/* EN/RU: See graphics.hpp. / См. graphics.hpp. */
FVM_Result GraphicsOperation::shader(FVM_Object &clip, bool stroke, size_t count,
    const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    const Type types[] = {ShaderType, MatrixType};
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
        const FVM_Result status = frame_.coerce_operand(values[i], types[i], FVM_AVM2_NO_CLASS);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Affine matrix = {1, 0, 0, 1, 0, 0};
    if (count > 1 && values[1].type != FVM_VALUE_NULL)
    {
        const FVM_Object *value = matrix_value(context, values[1]);
        if (!value)
        {
            return FVM_INVALID_ARGUMENT;
        }
        matrix = matrix_snapshot(*value);
    }
    const FVM_Result status = fvm_graphics_clip_shader_fill(context, &clip,
        values[0].type == FVM_VALUE_OBJECT ? values[0].object : 0,
        &matrix, stroke ? 1 : 0, frame_.script_.movie.swf_version);
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeArgumentError, "Invalid Graphics shader", 2004);
    }
    if (status == FVM_UNSUPPORTED)
    {
        return raise_error(context, NativeIllegalOperationError, "Graphics shader outside finite CPU profile",
            FVM_AVM2_UNIMPLEMENTED_METHOD_ERROR);
    }
    if (status == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return status;
}

}
