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
#include "flashvm/scene3d.h"
#include "../core/native_call_guard.hpp"
#include "../standard/geometry_support.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cmath>
#include <limits>
#include <memory>

namespace fvm_avm2
{
namespace
{
const double DefaultCenter = 250.0; /* Independent Player camera center in pixels. */
const double DefaultFov = 55.0; /* Horizontal aperture in degrees. */
const double StraightAngle = 180.0; /* Exclusive upper limit in degrees. */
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
    const FVM_Scene3DProjection projection = {degrees, x, y};
    FVM_Scene3DCamera camera;
    return fvm_scene3d_projection_to_camera(&projection, 2 * half_width, &camera) == FVM_OK ?
        static_cast<float>(camera.focal) : std::numeric_limits<float>::quiet_NaN();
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


namespace
{
/* EN: Convert copied numeric settings without retaining caller pointers.
 * RU: Преобразовать копию параметров без удержания указателей вызывающего. */
ProjectionData projection_data(const FVM_Scene3DProjection &projection, double width)
{
    ProjectionData data;
    data.degrees = projection.field_of_view;
    data.half_width = width / 2;
    data.x = projection.center_x;
    data.y = projection.center_y;
    return data;
}


/* [GC:] EN: Create an independent camera or a distinct proxy retaining its
 * target through a traced resource-result edge, not a raw C++ pointer.
 * RU: Создать отдельную камеру либо связанную обёртку, удерживающую
 * цель трассируемой ссылкой resource_result, а не указателем C++. */
FVM_Result new_projection(FVM_Context *context, const ProjectionData &data,
                          FVM_Object *target, FVM_Value &out)
{
    FVM_NativeCallGuard guard(context);
    std::auto_ptr<ProjectionData> copy(new ProjectionData(data));
    FVM_Object *object = 0;
    const FVM_Result status = fvm_object_create(context, &object);
    if (status == FVM_OK)
    {
        object->resource_kind = FVM_RESOURCE_AVM2_PROJECTION;
        object->resource = copy.release();
        object->release_resource = release_projection;
        if (target)
        {
            object->resource_result = fvm_movieclip_storage::object(target);
            object->resource_result_valid = true;
        }
        out = fvm_movieclip_storage::object(object);
    }
    return status;
}


/* [GC:] EN: Read the current clip's numeric settings, not the snapshot in a
 * different proxy. If the camera was cleared, retain the last observed local
 * copy without silently recreating a projection. A later assignment to the
 * same clip becomes visible to the proxy again.
 * RU: Прочитать текущие параметры клипа, а не копию другой обёртки.
 * Если камера удалена, оставить последнюю наблюдавшуюся копию без
 * скрытого восстановления проекции. Позднейшее присваивание тому же
 * клипу снова видно через обёртку. */
FVM_Result snapshot(FVM_Object &receiver, ProjectionData &out, FVM_Object *&target)
{
    ProjectionData &stored = *static_cast<ProjectionData *>(receiver.resource);
    out = stored;
    target = 0;
    if (!receiver.resource_result_valid)
    {
        return FVM_OK;
    }
    const FVM_Value &edge = receiver.resource_result;
    if (edge.type != FVM_VALUE_OBJECT || !edge.object || edge.object->owner != receiver.owner)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Scene3DProjection projection;
    double width = 0;
    const FVM_Result status = fvm_scene3d_clip_get_projection(receiver.owner, edge.object, &projection, &width);
    if (status == FVM_OK)
    {
        out = projection_data(projection, width);
        stored = out;
        target = edge.object;
    }
    return status == FVM_NOT_FOUND ? FVM_OK : status;
}


/* [GC:] EN: Validate a candidate completely and commit through the same
 * C ABI as native embedding hosts. A detached proxy updates only its copy.
 * RU: Полностью проверить кандидата и записать через тот же C ABI, что
 * используют хосты. Отвязанная обёртка изменяет только свою копию. */
FVM_Result publish(FVM_Object &receiver, FVM_Object *target, const ProjectionData &candidate, int error)
{
    const FVM_Scene3DProjection projection = {candidate.degrees, candidate.x, candidate.y};
    FVM_Scene3DCamera camera;
    FVM_Result status = fvm_scene3d_projection_to_camera(&projection, 2 * candidate.half_width, &camera);
    if (status == FVM_OK && target)
    {
        status = fvm_scene3d_clip_set_projection(receiver.owner, target, &projection);
    }
    if (status == FVM_OK)
    {
        *static_cast<ProjectionData *>(receiver.resource) = candidate;
    }
    return status == FVM_INVALID_ARGUMENT ? raise_error(receiver.owner, NativeArgumentError,
        "Invalid projection parameter", error) : status;
}
}


/* [GC:] EN/RU: See perspective.hpp. / См. perspective.hpp. */
FVM_Result read_projection_transform(FVM_Object &target, FVM_Value &out)
{
    FVM_Scene3DProjection projection;
    double width = 0;
    const FVM_Result status = fvm_scene3d_clip_get_projection(target.owner, &target, &projection, &width);
    if (status == FVM_NOT_FOUND)
    {
        default_value(ObjectType, out);
        return FVM_OK;
    }
    return status == FVM_OK ? new_projection(target.owner, projection_data(projection, width), &target, out) :
        status;
}


/* [GC:] EN/RU: See perspective.hpp. / См. perspective.hpp. */
FVM_Result write_projection_transform(FVM_Object &target, FVM_Value value)
{
    FVM_Context *context = target.owner;
    const FVM_Result typed = coerce(context, value, ProjectionType);
    if (typed != FVM_OK)
    {
        return typed == FVM_ERROR ? raise_error(context, NativeTypeError,
            "Expected PerspectiveProjection or null", FVM_AVM2_COERCION_ERROR) : typed;
    }
    if (value.type == FVM_VALUE_NULL)
    {
        return fvm_scene3d_clip_set_projection(context, &target, 0);
    }
    ProjectionData data;
    FVM_Object *source = 0;
    const FVM_Result status = snapshot(*value.object, data, source);
    if (status != FVM_OK)
    {
        return status;
    }
    const FVM_Scene3DProjection projection = {data.degrees, data.x, data.y};
    const FVM_Result written = fvm_scene3d_clip_set_projection(context, &target, &projection);
    return written == FVM_INVALID_ARGUMENT ? raise_error(context, NativeArgumentError,
        "Invalid spatial projection", FVM_AVM2_SPATIAL_MATRIX_ERROR) : written;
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
    return new_projection(context, ProjectionData(), 0, out);
}


/* [GC:] EN/RU: See perspective.hpp. / См. perspective.hpp. */
FVM_Result ProjectionOperation::read(FVM_Object &receiver, const FVM_Value &key, FVM_Value &out)
{
    ProjectionData data;
    FVM_Object *target = 0;
    const FVM_Result status = snapshot(receiver, data, target);
    if (status != FVM_OK)
    {
        return status;
    }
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
FVM_Result ProjectionOperation::write(FVM_Object &receiver, const FVM_Value &key, const FVM_Value &value)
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
        FVM_Result status = fvm_geometry_detail::numbers(context, value.object, fields, 2, center);
        if (status != FVM_OK)
        {
            return status;
        }
        ProjectionData data;
        FVM_Object *target = 0;
        status = snapshot(receiver, data, target);
        if (status != FVM_OK)
        {
            return status;
        }
        data.x = center[0];
        data.y = center[1];
        return publish(receiver, target, data, FVM_AVM2_SPATIAL_MATRIX_ERROR);
    }
    const bool field = core_name(key, "fieldOfView");
    if (!field && !core_name(key, "focalLength"))
    {
        return raise_error(context, NativeReferenceError, "PerspectiveProjection is sealed", FVM_AVM2_SEALED_WRITE_ERROR);
    }
    FVM_Value number = value;
    FVM_Result status = frame_.coerce_operand(number, NumberType, FVM_AVM2_NO_CLASS);
    if (status != FVM_OK)
    {
        return status;
    }

    /* EN: Guest Number conversion can replace or clear the clip camera.
     * Snapshot only after it completes; never publish stale settings.
     * RU: Гостевое приведение Number может заменить или удалить камеру.
     * Получить копию лишь после завершения, не публиковать устаревшие поля. */
    ProjectionData data;
    FVM_Object *target = 0;
    status = snapshot(receiver, data, target);
    if (status != FVM_OK)
    {
        return status;
    }
    if (field)
    {
        if (!(number.number > 0 && number.number < StraightAngle))
        {
            return raise_error(context, NativeArgumentError, "Invalid projection parameter", InvalidField);
        }
        data.degrees = number.number;
    }
    else if (fvm_scene3d_projection_from_focal(2 * data.half_width, number.number, &data.degrees) != FVM_OK)
    {
        return raise_error(context, NativeArgumentError, "Invalid projection parameter", InvalidFocus);
    }
    return publish(receiver, target, data, field ? InvalidField : InvalidFocus);
}


/* [GC:] EN/RU: See perspective.hpp. / См. perspective.hpp. */
FVM_Result ProjectionOperation::method(FVM_Object &receiver, const FVM_Value &key, size_t count, FVM_Value &out)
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
    ProjectionData data;
    FVM_Object *target = 0;
    const FVM_Result status = snapshot(receiver, data, target);
    if (status != FVM_OK)
    {
        return status;
    }
    Matrix3DData matrix;
    data.matrix(matrix);
    return new_matrix3d_value(context, matrix, out);
}
}
