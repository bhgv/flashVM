/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert FP11.0 Vector/Matrix uploads to the common C constant bank.
 * RU: Преобразовать загрузки Vector/Matrix FP11.0 в общий банк констант C API.
 */
#include "stage3d_private.hpp"
#include "abc_ids.h"
#include "../core/runtime.hpp"
#include "byte_array.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "matrix3d.hpp"
#include "vector_value.hpp"
#include "flashvm/graphics_program.h"
#include <limits>

namespace fvm_avm2
{
namespace
{


/* [GC:] EN: Report an invalid bank/source range without changing the device.
 * RU: Сообщить о неверном диапазоне банка/источника, не меняя устройство. */
FVM_Result range_error(FVM_Context *context)
{
    return raise_error(context, NativeRangeError, "Invalid Stage3D constant range", 0);
}


/* [GC:] EN: Coerce only scalar arguments before borrowing any guest payload.
 * User coercion may reenter the VM, so live device and data are obtained later.
 * RU: Привести скалярные аргументы до заимствования гостевых данных.
 * Приведение может вызвать VM повторно; устройство и данные получаем позже. */
FVM_Result convert(FVM_Context *context, fvm_detail::vector<FVM_Value> &values, bool matrix)
{
    FVM_Result result = coerce(context, values[0], StringType);
    if (result == FVM_OK)
    {
        result = coerce(context, values[1], IntType);
    }
    if (result == FVM_OK && values.size() == 4U)
    {
        result = coerce(context, values[3], matrix ? BooleanType : IntType);
    }
    return result;
}


/* [GC:] EN: Copy a checked Vector.<Number> prefix into a finite binary32
 * snapshot. The C API performs the final atomic write; no managed pointer
 * survives return. Default -1 consumes whole registers, not partial lanes.
 * RU: Копировать проверенное начало Vector.<Number> в снимок binary32.
 * Окончательная атомарная запись — в C API; указатель не сохраняется.
 * -1 по умолчанию использует целые регистры, не неполные компоненты. */
FVM_Result upload_vector(FVM_Context *context, FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, unsigned int first, unsigned int limit, unsigned int flags,
    const fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work)
{
    const VectorValue *vector = vector_value(context, values[2]);
    if (!vector || vector->type != VectorNumberType)
    {
        return raise_error(context, NativeTypeError, "Constant upload requires Vector.<Number>",
            values[2].type == FVM_VALUE_NULL ? 2007 : 1034);
    }
    const double requested = values.size() == 4U ? values[3].number : -1;
    const size_t available = vector->elements.size() / FVM_STAGE3D_REGISTER_COMPONENTS;
    if (requested < -1 || (requested == -1 &&
        vector->elements.size() % FVM_STAGE3D_REGISTER_COMPONENTS != 0) ||
        requested > static_cast<double>(available))
    {
        return range_error(context);
    }
    const size_t count = requested == -1 ? available : static_cast<size_t>(requested);
    if (count > limit - first)
    {
        return range_error(context);
    }
    const size_t lanes = count * FVM_STAGE3D_REGISTER_COMPONENTS;
    const FVM_Result charged = charge_byte_array(work, lanes * sizeof(float));
    if (charged != FVM_OK)
    {
        return charged;
    }
    float snapshot[FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS * FVM_STAGE3D_REGISTER_COMPONENTS];
    const double max = std::numeric_limits<float>::max();
    for (size_t i = 0; i < lanes; ++i)
    {
        const double value = vector->elements[i].number;
        if (!(value >= -max && value <= max))
        {
            return context3d_result(context, FVM_INVALID_ARGUMENT);
        }
        snapshot[i] = static_cast<float>(value);
    }
    return context3d_result(context, fvm_graphics_program_set_constants_options(device, stage,
        first, static_cast<unsigned int>(count), snapshot, lanes, flags));
}


/* [GC:] EN: Copy exactly four registers from Matrix3D.rawData order, or
 * exchange columns/rows when requested. Preserve the matrix and existing
 * bank on failure. C API rejects nonfinite binary32 components atomically.
 * RU: Копировать ровно четыре регистра в порядке Matrix3D.rawData либо
 * обменять строки/столбцы. При ошибке матрица и банк не меняются.
 * C API атомарно отклоняет неконечные компоненты binary32. */
FVM_Result upload_matrix(FVM_Context *context, FVM_GraphicsDevice *device,
    FVM_GraphicsShaderStage stage, unsigned int first, unsigned int limit, unsigned int flags,
    const fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work)
{
    const Matrix3DData *matrix = matrix3d_value(context, values[2]);
    if (!matrix)
    {
        return raise_error(context, NativeTypeError, "Constant upload requires Matrix3D",
            values[2].type == FVM_VALUE_NULL ? 2007 : 1034);
    }
    if (FVM_MATRIX3D_ORDER > limit - first)
    {
        return range_error(context);
    }
    const FVM_Result charged = charge_byte_array(work, FVM_MATRIX3D_ELEMENTS * sizeof(float));
    if (charged != FVM_OK)
    {
        return charged;
    }
    const bool transpose = values.size() == 4U && values[3].boolean;
    float snapshot[FVM_MATRIX3D_ELEMENTS];
    for (unsigned int reg = 0; reg < FVM_MATRIX3D_ORDER; ++reg)
    {
        for (unsigned int lane = 0; lane < FVM_MATRIX3D_ORDER; ++lane)
        {
            snapshot[reg * FVM_MATRIX3D_ORDER + lane] = matrix->values[transpose ?
                lane * FVM_MATRIX3D_ORDER + reg : reg * FVM_MATRIX3D_ORDER + lane];
        }
    }
    return context3d_result(context, fvm_graphics_program_set_constants_options(device, stage,
        first, FVM_MATRIX3D_ORDER, snapshot, FVM_MATRIX3D_ELEMENTS, flags));
}
}


/* EN/RU: Contract/Договор — stage3d_objects.hpp. */
FVM_Result read_stage3d_program_type(const FVM_Value &name, FVM_Value &out)
{
    if (core_name(name, "VERTEX"))
    {
        return fvm_value_string(&out, "vertex");
    }
    if (core_name(name, "FRAGMENT"))
    {
        return fvm_value_string(&out, "fragment");
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: Contract/Договор — stage3d_private.hpp. */
size_t stage3d_constant_arity(const FVM_Value &name)
{
    return core_name(name, "setProgramConstantsFromVector") ||
        core_name(name, "setProgramConstantsFromMatrix") ? 4U : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: Contract/Договор — stage3d_private.hpp. */
FVM_Result call_stage3d_constants(FVM_Object &handle, const FVM_Value &name,
    fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = handle.owner;
    const bool matrix = core_name(name, "setProgramConstantsFromMatrix");
    const FVM_Result converted = convert(context, values, matrix);
    if (converted != FVM_OK)
    {
        return converted;
    }
    Stage3DDeviceLease *lease = context3d_live_lease(handle);
    FVM_GraphicsDevice *device = lease ? lease->device : 0;
    const bool standard = stage3d_standard_caller(context, lease);
    const unsigned int flags = standard ? FVM_GRAPHICS_PROGRAM_AGAL2_SUBSET : 0U;
    if (!device)
    {
        return context3d_result(context, FVM_NOT_FOUND);
    }
    FVM_GraphicsShaderStage stage;
    unsigned int limit;
    if (core_name(values[0], "vertex"))
    {
        stage = FVM_GRAPHICS_SHADER_VERTEX;
        limit = standard ? FVM_GRAPHICS_AGAL2_VERTEX_CONSTANTS : FVM_GRAPHICS_AGAL_CONSTANTS;
    }
    else if (core_name(values[0], "fragment"))
    {
        stage = FVM_GRAPHICS_SHADER_FRAGMENT;
        limit = standard ? FVM_GRAPHICS_AGAL2_FRAGMENT_CONSTANTS : FVM_GRAPHICS_AGAL_FRAGMENT_CONSTANTS;
    }
    else
    {
        return raise_error(context, NativeArgumentError, "Invalid Context3DProgramType", 2008);
    }
    if (values[1].number < 0 || values[1].number > limit)
    {
        return range_error(context);
    }
    const unsigned int first = static_cast<unsigned int>(values[1].number);
    return matrix ? upload_matrix(context, device, stage, first, limit, flags, values, work) :
        upload_vector(context, device, stage, first, limit, flags, values, work);
}
}
