/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish numeric clip poses, live Matrix3D attachments and affine
 * fallbacks transactionally. Both attachment edges are managed by the collector.
 * RU: Транзакционно публиковать числовые позы клипов, привязки живых Matrix3D
 * и аффинную замену. Обе ссылки привязки обслуживает сборщик мусора.
 */
#include "../standard/movieclip_pointer_dirty.hpp"
#include "scene3d_clip_state.hpp"
#include "flashvm/movieclip.h"
#include "flashvm/stage.h"
#include "../avm2/matrix3d.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/movieclip_state.hpp"
#include "../standard/transform_scene.hpp"
#include "../standard/transform_constants.h"
#include "../standard/transform_transaction.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cmath>
#include <cstring>
#include <limits>
#include <new>

namespace
{
using namespace fvm_scene3d_detail;
using fvm_avm2::Matrix3DData;
using fvm_avm2::SpatialBasisState;
using fvm_movieclip_storage::Properties;


/* EN: Borrow a typed context-owned Matrix3D payload or return null.
 * RU: Заимствовать типизированные данные Matrix3D контекста либо вернуть ноль. */
Matrix3DData *coefficients(FVM_Context *context, FVM_Object *matrix)
{
    return fvm_avm2::matrix3d_value(context, fvm_movieclip_storage::object(matrix));
}


/* EN: Validate all coefficients, including the Z and homogeneous components.
 * RU: Проверить все коэффициенты, в том числе Z и однородные компоненты. */
bool finite_matrix(const float *values)
{
    for (unsigned int i = 0; i < FVM_SCENE3D_MATRIX_ELEMENTS; ++i)
    {
        if (!(std::fabs(values[i]) <= std::numeric_limits<float>::max()))
        {
            return false;
        }
    }
    return true;
}


/* EN: Extract the unprojected 2D transform used by the legacy renderer.
 * RU: Извлечь непроецированное преобразование 2D для прежнего отрисовщика. */
FVM_Affine fallback_matrix(const float *values)
{
    const unsigned int column = FVM_MATRIX3D_ORDER;
    const FVM_Affine result = {values[0], values[1], values[column], values[column + 1],
        values[column * 3], values[column * 3 + 1]};
    return result;
}


/* [GC:] EN: Read the matrix-to-clip ownership edge. Private snapshot matrices
 * have no owner. The resource-result slot is traced alongside normal fields.
 * RU: Прочитать связь владения матрица-клип. Закрытые копии не имеют владельца.
 * Слот resource_result трассируется вместе с обычными полями. */
FVM_Result matrix_owner(FVM_Object *matrix, FVM_Object *&owner)
{
    owner = 0;
    if (matrix->resource_result_valid)
    {
        const FVM_Value &value = matrix->resource_result;
        if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != matrix->owner)
        {
            return FVM_INVALID_ARGUMENT;
        }
        owner = value.object;
    }
    return FVM_OK;
}


/* [GC:] EN: Install or clear the reverse managed edge without allocation.
 * Never call before the clip's pose and affine transaction has succeeded.
 * RU: Установить либо очистить обратную управляемую ссылку без выделения.
 * Вызывать только после успешной транзакции позы и affine клипа. */
void set_owner(FVM_Object *matrix, FVM_Object *clip)
{
    matrix->resource_result = fvm_movieclip_storage::object(clip);
    matrix->resource_result_valid = clip != 0;
}


/* [GC:] EN: Read the clip's private pose edge and validate reciprocal ownership.
 * data and key refer to the current native state under the caller's guard.
 * RU: Прочитать приватную позу клипа и проверить обратное владение.
 * data и key относятся к текущему состоянию под барьером вызывающего. */
FVM_Result pose_object(FVM_Context *context, FVM_Object *clip, FVM_Object &data,
                       const fvm_detail::string &key, FVM_Object *&out)
{
    const Properties::const_iterator field = data.properties.find(key);
    if (field == data.properties.end())
    {
        out = 0;
        return FVM_OK;
    }
    FVM_Object *matrix = field->second.type == FVM_VALUE_OBJECT ? field->second.object : 0;
    FVM_Object *owner = 0;
    if (!coefficients(context, matrix) || matrix_owner(matrix, owner) != FVM_OK || (owner && owner != clip))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = matrix;
    return FVM_OK;
}


/* [GC:] EN: Replace the pose and optionally apply affine under one native barrier.
 * Insert the next edge first, so apply_matrix stages a complete graph. On failure
 * restore the previous edge using the already allocated map key. Detach the
 * previous live matrix and attach next only after success, with no allocations.
 * RU: Заменить позу и при необходимости применить affine под одним барьером.
 * Сначала поместить новую ссылку, чтобы apply_matrix готовила полный граф.
 * При отказе восстановить предыдущую ссылку существующим ключом. Отвязать
 * старую живую матрицу и привязать next только после успеха, без выделений. */
FVM_Result replace_pose(FVM_Context *context, FVM_Object *clip, FVM_Object &data,
                        FVM_Object *next, bool bind, const FVM_Affine *affine)
{
    const fvm_detail::string key(PoseKey);
    FVM_Object *previous = 0;
    FVM_Result status = pose_object(context, clip, data, key, previous);
    if (status != FVM_OK)
    {
        return status;
    }
    if (next)
    {
        FVM_Object *owner = 0;
        if (matrix_owner(next, owner) != FVM_OK || (owner && (owner != clip || previous != next)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        data.properties[key] = fvm_movieclip_storage::object(next);
    }
    status = affine ? fvm_movieclip_set_matrix(context, clip, affine) : FVM_OK;
    if (status != FVM_OK)
    {
        if (next && previous)
        {
            data.properties.find(key)->second = fvm_movieclip_storage::object(previous);
        }
        else if (next)
        {
            data.properties.erase(key);
        }
        return status;
    }
    if (!next)
    {
        data.properties.erase(key);
    }
    if (previous != next)
    {
        fvm_pointer::geometry(*clip);
    }
    if (previous && previous != next && previous->resource_result_valid)
    {
        set_owner(previous, 0);
    }
    if (next && bind)
    {
        set_owner(next, clip);
    }
    return FVM_OK;
}


/* [GC:] EN: Commit staged coefficients to the existing pose after its XY transaction.
 * Called with validated reciprocal edges and an active barrier. No allocation
 * after the affine commit; the payload object is never replaced.
 * RU: Опубликовать подготовленные коэффициенты существующей позы после XY.
 * Вызывать с проверенными ссылками и барьером. После affine нет выделений;
 * объект данных не заменяется. */
FVM_Result publish_attached(FVM_Context *context, FVM_Object *clip,
                            FVM_Object *matrix, const FVM_Scene3DMatrix &values,
                            const SpatialBasisState *basis = 0)
{
    Matrix3DData &destination = *coefficients(context, matrix);
    if (!finite_matrix(values.values))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Affine affine = fallback_matrix(values.values);
    const FVM_Result status = fvm_movieclip_set_matrix(context, clip, &affine);
    if (status != FVM_OK)
    {
        return status;
    }
    SpatialBasisState &state = fvm_avm2::matrix3d_spatial_basis(*matrix);
    if (basis)
    {
        state = *basis;
    }
    else if (!fvm_avm2::spatial_basis_same_linear(destination, values.values))
    {
        state.valid = false;
    }
    std::memcpy(destination.values, values.values, sizeof(values.values));
    return fvm_stage_request_update(context);
}


/* [GC:] EN: Create independent finite coefficients and replace the clip's pose;
 * caller has validated the clip and owns the native barrier. Optional affine
 * is published with the snapshot, never with the caller's pointer.
 * RU: Создать независимые конечные коэффициенты и заменить позу клипа;
 * вызывающий проверил клип и держит нативный барьер. Необязательная affine
 * публикуется со снимком, указатель вызывающего не сохраняется. */
FVM_Result replace_numeric(FVM_Context *context, FVM_Object *clip, FVM_Object &data,
                           const FVM_Scene3DMatrix *matrix, const FVM_Affine *affine,
                           const SpatialBasisState *basis = 0)
{
    FVM_Object *next = 0;
    if (matrix)
    {
        if (!finite_matrix(matrix->values))
        {
            return FVM_INVALID_ARGUMENT;
        }
        Matrix3DData copy;
        std::memcpy(copy.values, matrix->values, sizeof(copy.values));
        FVM_Value value;
        const FVM_Result status = fvm_avm2::new_matrix3d_value(context, copy, value);
        if (status != FVM_OK)
        {
            return status;
        }
        next = value.object;
        if (basis)
        {
            fvm_avm2::matrix3d_spatial_basis(*next) = *basis;
        }
    }
    return replace_pose(context, clip, data, next, false, affine);
}
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_pose(FVM_Context *context, FVM_Object *clip,
                                               const FVM_Scene3DMatrix *matrix)
{
    FVM_Object *data = 0;
    if (clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        return replace_numeric(context, clip, *data, matrix, 0);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_transform(FVM_Context *context, FVM_Object *clip,
                                                    const FVM_Affine *affine,
                                                    const FVM_Scene3DMatrix *matrix)
{
    FVM_Object *data = 0;
    if ((affine && matrix) || clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        if (matrix)
        {
            const FVM_Affine fallback = fallback_matrix(matrix->values);
            return replace_numeric(context, clip, *data, matrix, &fallback);
        }
        return replace_numeric(context, clip, *data, 0, affine);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_copy_transform(FVM_Context *context, FVM_Object *destination,
                                                      FVM_Object *source)
{
    FVM_Object *source_data = 0, *destination_data = 0;
    if (clip_state(context, source, source_data) != FVM_OK ||
        clip_state(context, destination, destination_data) != FVM_OK ||
        fvm_movieclip_is_class_prototype(source) || fvm_movieclip_is_class_prototype(destination))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (source == destination)
    {
        return FVM_OK;
    }
    try
    {
        FVM_ObjectRootScope source_root(context, source);
        FVM_ObjectRootScope destination_root(context, destination);
        FVM_NativeCallGuard guard(context);
        FVM_Affine affine;
        double color[FVM_TRANSFORM_COLOR_COMPONENT_COUNT];

        /* [GC:] EN: Read callback-capable legacy geometry before opening the
         * destination transaction; snapshot the final source attachment after
         * any guest coercions. RU: Прочитать старую геометрию с возможными
         * callback до транзакции цели; скопировать актуальную привязку после
         * всех гостевых приведений. */
        FVM_Result status = fvm_movieclip_get_matrix(context, source, &affine);
        if (status == FVM_OK)
        {
            status = fvm_transform_scene_color(context, source, false, color);
        }
        if (status == FVM_OK)
        {
            status = clip_state(context, source, source_data);
        }
        if (status == FVM_OK)
        {
            status = clip_state(context, destination, destination_data);
        }
        FVM_Object *matrix = 0;
        if (status == FVM_OK)
        {
            status = pose_object(context, source, *source_data, PoseKey, matrix);
        }
        if (status != FVM_OK)
        {
            return status;
        }
        FVM_Scene3DMatrix pose;
        SpatialBasisState basis;
        if (matrix)
        {
            const Matrix3DData &data = *coefficients(context, matrix);
            std::memcpy(pose.values, data.values, sizeof(pose.values));
            if (!finite_matrix(pose.values))
            {
                return FVM_INVALID_ARGUMENT;
            }
            basis = fvm_avm2::matrix3d_spatial_basis(*matrix);
            affine = fallback_matrix(pose.values);
        }

        /* [GC:] EN: Color first, pose last: only successful pose publication
         * can detach the old live Matrix3D. A rollback restores both maps
         * and never needs to reconstruct a cleared reverse edge.
         * RU: Сначала цвет, затем поза: лишь успешная публикация позы
         * отвязывает старую живую Matrix3D. Откат восстанавливает обе карты
         * и не требует воспроизводить удалённую обратную ссылку. */
        fvm_transform_detail::CopyTransaction transaction(*destination, *destination_data);
        status = fvm_transform_scene_set_color(context, destination, color);
        if (status == FVM_OK)
        {
            status = replace_numeric(context, destination, *destination_data, matrix ? &pose : 0,
                                     &affine, matrix ? &basis : 0);
        }
        if (status == FVM_OK)
        {
            transaction.commit();
            return fvm_stage_request_update(context);
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_bind_matrix3d(FVM_Context *context, FVM_Object *clip,
                                                    FVM_Object *matrix)
{
    FVM_Object *data = 0;
    if (clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Matrix3DData *value = coefficients(context, matrix);
    FVM_Object *owner = 0;
    if (!value || matrix_owner(matrix, owner) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (owner && owner != clip)
    {
        return FVM_ERROR;
    }
    if (!finite_matrix(value->values))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        const FVM_Affine affine = fallback_matrix(value->values);
        const FVM_Result status = replace_pose(context, clip, *data, matrix, true, &affine);
        if (status == FVM_OK)
        {
            return fvm_stage_request_update(context);
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_get_matrix3d(FVM_Context *context, FVM_Object *clip,
                                                    FVM_Object **out)
{
    FVM_Object *data = 0;
    if (!out || clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *matrix = 0;
        const FVM_Result status = pose_object(context, clip, *data, PoseKey, matrix);
        if (status != FVM_OK || !matrix)
        {
            return status == FVM_OK ? FVM_NOT_FOUND : status;
        }
        /* [GC:] EN: A numeric-only snapshot becomes live on its first script
         * read, without changing its independent affine fallback.
         * RU: Числовая копия становится живой при первом чтении скриптом,
         * не меняя независимой affine. */
        set_owner(matrix, clip);
        *out = matrix;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_matrix3d_set(FVM_Context *context, FVM_Object *matrix,
                                              const FVM_Scene3DMatrix *values)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || !values)
    {
        return FVM_INVALID_ARGUMENT;
    }
    Matrix3DData *destination = coefficients(context, matrix);
    FVM_Object *clip = 0;
    if (!destination || matrix_owner(matrix, clip) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        const FVM_Scene3DMatrix copy = *values;
        if (clip)
        {
            FVM_Object *data = 0;
            FVM_Object *current = 0;
            if (clip_state(context, clip, data) != FVM_OK ||
                pose_object(context, clip, *data, PoseKey, current) != FVM_OK || current != matrix)
            {
                return FVM_INVALID_ARGUMENT;
            }
            return publish_attached(context, clip, matrix, copy);
        }
        /* EN: Detached matrices keep the existing IEEE coefficient contract.
         * RU: Отдельные матрицы сохраняют прежний контракт IEEE. */
        if (!fvm_avm2::spatial_basis_same_linear(*destination, copy.values))
        {
            fvm_avm2::matrix3d_spatial_basis(*matrix).valid = false;
        }
        std::memcpy(destination->values, copy.values, sizeof(copy.values));
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


namespace
{
/* EN: Distinguish scalar families within the shared transaction, not public ABI.
 * RU: Различать группы скаляров внутри общей транзакции, а не в открытом ABI. */
enum ScalarFamily
{
    Translation, Scale, Rotation
};


/* EN: Identify a property that must promote a local affine clip on write.
 * RU: Определить свойство, при записи которого 2D-клип переводится в 3D. */
bool promotes(ScalarFamily family, unsigned int axis)
{
    return family == Rotation ? axis != FVM_SCENE3D_AXIS_Z : axis == FVM_SCENE3D_AXIS_Z;
}


/* [GC:] EN: Read scale or rotation from the current pose without borrowing a
 * live attachment or modifying its authoring state. Affine-only scalars retain
 * their original native route except the new 3D defaults.
 * RU: Прочитать масштаб или поворот из позы без заимствования живой матрицы
 * и без изменения состояния скаляров. Для 2D оставить прежний нативный путь,
 * кроме новых значений 3D по умолчанию. */
FVM_Result read_basis(FVM_Context *context, FVM_Object *clip, ScalarFamily family,
                      unsigned int axis, double *out)
{
    FVM_Object *data = 0;
    if (!out || axis >= FVM_SCENE3D_AXIS_COUNT || clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        FVM_Object *matrix = 0;
        const FVM_Result status = pose_object(context, clip, *data, PoseKey, matrix);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!matrix)
        {
            if (!promotes(family, axis))
            {
                return FVM_NOT_FOUND;
            }
            *out = family == Scale ? 1.0 : 0.0;
            return FVM_OK;
        }
        SpatialBasisState basis = fvm_avm2::matrix3d_spatial_basis(*matrix);
        if (!basis.valid)
        {
            fvm_avm2::spatial_basis_extract(*coefficients(context, matrix), basis);
        }
        *out = family == Scale ? basis.scale[axis] : basis.rotation[axis];
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Stage one scalar against the latest local pose, or promote affine.
 * Preserve all metadata until the native XY transaction commits. Affine reads
 * can call guest code, so re-check the current attachment before staging.
 * RU: Подготовить скаляр для текущей локальной позы либо перевести affine.
 * До публикации нативной XY сохранить все метаданные. Чтение affine может
 * вызвать гостевой код, поэтому заново проверить привязку перед подготовкой. */
FVM_Result edit_scalar(FVM_Context *context, FVM_Object *clip, ScalarFamily family,
                       unsigned int axis, double value)
{
    FVM_Object *data = 0;
    if (axis >= FVM_SCENE3D_AXIS_COUNT || clip_state(context, clip, data) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_NativeCallGuard guard(context);
        const fvm_detail::string key(PoseKey);
        FVM_Object *matrix = 0;
        FVM_Result status = pose_object(context, clip, *data, key, matrix);
        if (status != FVM_OK)
        {
            return status;
        }
        if (!matrix && !promotes(family, axis))
        {
            return FVM_NOT_FOUND;
        }
        const double limit = family == Rotation ? std::numeric_limits<double>::max() :
            std::numeric_limits<float>::max();
        if (!(std::fabs(value) <= limit))
        {
            return FVM_INVALID_ARGUMENT;
        }

        FVM_Scene3DMatrix pose;
        if (!matrix)
        {
            FVM_Affine affine;
            status = fvm_movieclip_get_matrix(context, clip, &affine);
            if (status != FVM_OK)
            {
                return status;
            }
            status = clip_state(context, clip, data);
            if (status == FVM_OK)
            {
                status = pose_object(context, clip, *data, key, matrix);
            }
            if (status != FVM_OK)
            {
                return status;
            }
            if (!matrix)
            {
                status = fvm_scene3d_from_affine(&affine, &pose);
                if (status != FVM_OK)
                {
                    return status;
                }
            }
        }
        SpatialBasisState basis;
        std::memset(&basis, 0, sizeof(basis));
        if (matrix)
        {
            const Matrix3DData *current = coefficients(context, matrix);
            std::memcpy(pose.values, current->values, sizeof(pose.values));
            basis = fvm_avm2::matrix3d_spatial_basis(*matrix);
        }
        if (family == Translation)
        {
            pose.values[FVM_MATRIX3D_ORDER * FVM_MATRIX3D_COMPONENTS + axis] =
                static_cast<float>(value);
        }
        else
        {
            Matrix3DData candidate;
            std::memcpy(candidate.values, pose.values, sizeof(pose.values));
            if (!fvm_avm2::spatial_basis_edit(candidate, basis, family == Rotation, axis, value))
            {
                return FVM_INVALID_ARGUMENT;
            }
            std::memcpy(pose.values, candidate.values, sizeof(pose.values));
        }
        const SpatialBasisState *authored = family == Translation ? 0 : &basis;
        if (matrix)
        {
            return publish_attached(context, clip, matrix, pose, authored);
        }
        const FVM_Affine fallback = fallback_matrix(pose.values);
        status = replace_numeric(context, clip, *data, &pose, &fallback, authored);
        return status == FVM_OK ? fvm_stage_request_update(context) : status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_translation(FVM_Context *context, FVM_Object *clip,
                                                       unsigned int axis, double value)
{
    return edit_scalar(context, clip, Translation, axis, value);
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_get_scale(FVM_Context *context, FVM_Object *clip,
                                                 unsigned int axis, double *out)
{
    return read_basis(context, clip, Scale, axis, out);
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_scale(FVM_Context *context, FVM_Object *clip,
                                                 unsigned int axis, double value)
{
    return edit_scalar(context, clip, Scale, axis, value);
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_get_rotation(FVM_Context *context, FVM_Object *clip,
                                                    unsigned int axis, double *out)
{
    return read_basis(context, clip, Rotation, axis, out);
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_rotation(FVM_Context *context, FVM_Object *clip,
                                                    unsigned int axis, double value)
{
    return edit_scalar(context, clip, Rotation, axis, value);
}
