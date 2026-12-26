/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish numeric clip poses, live Matrix3D attachments and affine
 * fallbacks transactionally. Both attachment edges are managed by the collector.
 * RU: Транзакционно публиковать числовые позы клипов, привязки живых Matrix3D
 * и аффинную замену. Обе ссылки привязки обслуживает сборщик мусора.
 */
#include "scene3d_clip_state.hpp"
#include "flashvm/movieclip.h"
#include "flashvm/stage.h"
#include "../avm2/matrix3d.hpp"
#include "../core/native_call_guard.hpp"
#include "../standard/movieclip_storage.hpp"
#include <cmath>
#include <cstring>
#include <limits>
#include <new>

namespace
{
using namespace fvm_scene3d_detail;
using fvm_avm2::Matrix3DData;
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
                            Matrix3DData &destination, const FVM_Scene3DMatrix &values)
{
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
                           const FVM_Scene3DMatrix *matrix, const FVM_Affine *affine)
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
            return publish_attached(context, clip, *destination, copy);
        }
        /* EN: Detached matrices keep the existing IEEE coefficient contract.
         * RU: Отдельные матрицы сохраняют прежний контракт IEEE. */
        std::memcpy(destination->values, copy.values, sizeof(copy.values));
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See scene3d.h. / См. scene3d.h. */
extern "C" FVM_Result fvm_scene3d_clip_set_translation(FVM_Context *context, FVM_Object *clip,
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
        if (!matrix && axis != FVM_SCENE3D_AXIS_Z)
        {
            /* EN: Keep the old 2D path, including its rounding and errors.
             * RU: Сохранить путь 2D, его округление и ошибки. */
            return FVM_NOT_FOUND;
        }
        if (!(std::fabs(value) <= std::numeric_limits<float>::max()))
        {
            return FVM_INVALID_ARGUMENT;
        }

        const unsigned int index = FVM_MATRIX3D_ORDER * FVM_MATRIX3D_COMPONENTS + axis;
        FVM_Scene3DMatrix pose;
        if (!matrix)
        {
            FVM_Affine affine;
            status = fvm_movieclip_get_matrix(context, clip, &affine);
            if (status != FVM_OK)
            {
                return status;
            }
            /* [GC:] EN: Affine conversions may run script. Re-read the current
             * pose rather than overwrite a new attachment from a callback.
             * RU: Приведение affine может вызвать скрипт. Прочитать текущую
             * позу заново вместо перезаписи новой привязки из callback. */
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
                pose.values[index] = static_cast<float>(value);
                const FVM_Affine fallback = fallback_matrix(pose.values);
                status = replace_numeric(context, clip, *data, &pose, &fallback);
                return status == FVM_OK ? fvm_stage_request_update(context) : status;
            }
        }
        Matrix3DData *destination = coefficients(context, matrix);
        std::memcpy(pose.values, destination->values, sizeof(pose.values));
        pose.values[index] = static_cast<float>(value);
        return publish_attached(context, clip, *destination, pose);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
