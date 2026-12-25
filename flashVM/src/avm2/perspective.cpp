/* Copyright (c) 2026 bhgv
 * EN: Convert between horizontal field of view, focal length and a 4x4 projection.
 * RU: Преобразовывать горизонтальный угол обзора, фокусное расстояние и проекцию 4x4.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "bitmap.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "matrix3d.hpp"
#include "perspective.hpp"
#include "../core/scene_numeric.hpp"
#include "../standard/geometry_support.hpp"
#include "../standard/math_constants.h"
#include "../standard/movieclip_storage.hpp"
#include <cmath>
#include <memory>

namespace fvm_avm2
{
namespace
{
const double DefaultCenter = 250.0; /* Independent Player camera center in pixels. */
const double DefaultFov = 55.0; /* Horizontal aperture in degrees. */
const double StraightAngle = 180.0; /* Exclusive upper limit in degrees. */
const double HalfRadians = FVM_MATH_CONSTANT_PI / (2 * StraightAngle); /* Degrees to half-angle radians. */
const int InvalidField = 2182; /* The field of view is outside its open interval. */
const int InvalidFocus = 2186; /* Focal length must be positive. */


/* EN: Dispose of the numeric camera owned by the finalized wrapper.
 * RU: Освободить числовую камеру финализированного объекта. */
void release_projection(void *resource)
{
    delete static_cast<ProjectionData *>(resource);
}
}


/* EN/RU: See perspective.hpp. / См. perspective.hpp. */
ProjectionData::ProjectionData() : degrees(DefaultFov), half_width(DefaultCenter), x(DefaultCenter), y(DefaultCenter)
{
}


/* EN/RU: See perspective.hpp. / См. perspective.hpp. */
float ProjectionData::focus() const
{
    return fvm_scene_detail::coefficient(half_width / std::tan(degrees * HalfRadians));
}


/* EN/RU: See perspective.hpp. / См. perspective.hpp. */
void ProjectionData::matrix(Matrix3DData &output) const
{
    output = Matrix3DData();
    const float focal = focus();
    output.values[0] = focal;
    output.values[5] = focal;
    output.values[11] = 1;
    output.values[15] = 0;
}


/* EN/RU: See perspective.hpp. / См. perspective.hpp. */
ProjectionData *projection_value(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *object = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    return object && object->owner == context && object->resource_kind == FVM_RESOURCE_AVM2_PROJECTION ?
        static_cast<ProjectionData *>(object->resource) : 0;
}


/* EN/RU: See perspective.hpp. / См. perspective.hpp. */
bool projection_member(const FVM_Value &key)
{
    return core_name(key, "projectionCenter") || core_name(key, "fieldOfView") ||
        core_name(key, "focalLength") || core_name(key, "toMatrix3D");
}


/* [GC:] EN/RU: See perspective.hpp. / См. perspective.hpp. */
FVM_Result ProjectionOperation::construct(size_t count, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count)
    {
        return raise_error(context, NativeArgumentError, "PerspectiveProjection takes no arguments",
                           FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    std::auto_ptr<ProjectionData> data(new ProjectionData);
    FVM_Object *object = 0;
    const FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_AVM2_PROJECTION;
        object->resource = data.release();
        object->release_resource = release_projection;
        out = fvm_movieclip_storage::object(object);
    }
    return status;
}


/* [GC:] EN/RU: See perspective.hpp. / См. perspective.hpp. */
FVM_Result ProjectionOperation::read(const ProjectionData &data, const FVM_Value &key, FVM_Value &out)
{
    if (core_name(key, "projectionCenter"))
    {
        const FVM_Value args[] = {fvm_movieclip_storage::number(data.x), fvm_movieclip_storage::number(data.y)};
        return BitmapOperation(frame_).construct(NativePoint, 2, args, out);
    }
    if (core_name(key, "fieldOfView"))
    {
        fvm_value_number(&out, data.degrees);
        return FVM_OK;
    }
    if (core_name(key, "focalLength"))
    {
        fvm_value_number(&out, data.focus());
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* EN/RU: See perspective.hpp. / См. perspective.hpp. */
FVM_Result ProjectionOperation::write(ProjectionData &data, const FVM_Value &key, const FVM_Value &value)
{
    FVM_Context *context = frame_.script_.context;
    if (core_name(key, "projectionCenter"))
    {
        if (bitmap_value_type(context, value) != PointType)
        {
            const bool missing = value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED;
            return raise_error(context, NativeTypeError, "Expected a projection center Point",
                               missing ? FVM_MATRIX3D_NULL_ARGUMENT : FVM_AVM2_COERCION_ERROR);
        }
        const char *const fields[] = {"x", "y"};
        double center[2];
        const FVM_Result status = fvm_geometry_detail::numbers(context, value.object, fields, 2, center);
        if (status == FVM_OK)
        {
            data.x = center[0];
            data.y = center[1];
        }
        return status;
    }
    const bool field = core_name(key, "fieldOfView");
    if (!field && !core_name(key, "focalLength"))
    {
        return raise_error(context, NativeReferenceError, "PerspectiveProjection is sealed", FVM_AVM2_SEALED_WRITE_ERROR);
    }
    FVM_Value number = value;
    const FVM_Result status = frame_.coerce_operand(number, NumberType, FVM_AVM2_NO_CLASS);
    if (status != FVM_OK)
    {
        return status;
    }
    if (number.number <= 0 || (field && number.number >= StraightAngle))
    {
        return raise_error(context, NativeArgumentError, "Invalid projection parameter", field ? InvalidField : InvalidFocus);
    }
    data.degrees = field ? number.number : std::atan(data.half_width / number.number) / HalfRadians;
    return FVM_OK;
}


/* [GC:] EN/RU: See perspective.hpp. / См. perspective.hpp. */
FVM_Result ProjectionOperation::method(const ProjectionData &data, const FVM_Value &key, size_t count, FVM_Value &out)
{
    if (!core_name(key, "toMatrix3D"))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = frame_.script_.context;
    if (count)
    {
        return raise_error(context, NativeArgumentError, "toMatrix3D takes no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    Matrix3DData matrix;
    data.matrix(matrix);
    return new_matrix3d_value(context, matrix, out);
}
}
