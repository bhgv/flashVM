/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture a validated Shader as immutable retained paint metadata.
 * RU: Снять проверенный Shader как неизменяемые метаданные стиля.
 */
#include "shader_paint.hpp"
#include "movieclip_storage.hpp"
#include "../avm2/shader_grid.hpp"
#include "../avm2/shader_snapshot.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../core/execution_work_scope.hpp"
#include "flashvm/graphics_shader.h"
#include <new>


namespace
{
using namespace fvm_movieclip_storage;


/* EN: Reject nonfinite or singular local transforms before capturing inputs.
 * RU: Отклонить неконечные и вырожденные матрицы до снятия входов. */
bool valid_matrix(const FVM_Affine &matrix)
{
    const double cells[] = {matrix.xx, matrix.xy, matrix.yx, matrix.yy, matrix.x0, matrix.y0};
    for (unsigned i = 0; i < 6; ++i)
    {
        if (!(cells[i] >= -1000000 && cells[i] <= 1000000))
        {
            return false;
        }
    }
    const double det = matrix.xx * matrix.yy - matrix.xy * matrix.yx;
    return det >= 1e-20 || det <= -1e-20;
}
}


/* EN/RU: See shader_paint.hpp. / См. shader_paint.hpp. */
bool fvm_shader_paint_record(const FVM_Object *record)
{
    return record && record->properties.find("shader") != record->properties.end();
}


/* EN/RU: See shader_paint.hpp. / См. shader_paint.hpp. */
FVM_Result fvm_movieclip_shader_style(FVM_Context *context, FVM_Object *data,
    const FVM_Value &shader, const FVM_Affine &matrix, bool stroke)
try
{
    using namespace fvm_avm2;
    if (!context || !data || data->owner != context ||
        library_value_id(context, shader) != NativeShader || !valid_matrix(matrix))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_NativeCallGuard guard(context);
    if (stroke)
    {
        FVM_Value active;
        if (field(data, "stroke", active) != FVM_OK || active.type != FVM_VALUE_NUMBER)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!active.number)
        {
            return FVM_OK;
        }
    }
    FVM_ExecutionWorkScope work(context);
    FVM_ObjectRootScope shader_root(context, shader.object);
    FVM_Value snapshot;
    FVM_Result status = snapshot_shader(context, shader, snapshot);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope snapshot_root(context, snapshot.object);
    ShaderGrid loader;
    status = loader.open(context, snapshot, work);
    if (status != FVM_OK)
    {
        return status;
    }
    if (loader.info().output_count != 3 && loader.info().output_count != 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Historical drawing APIs reject absent or malformed texture
     * bindings before selecting the paint. Reuse the normal input admission
     * without executing a sample. Contents may change before rendering.
     * RU: Исторические API рисования отклоняют отсутствующие или неверные
     * привязки до выбора стиля. Использовать общий допуск без исполнения
     * отсчёта; содержимое может измениться до рисования. */
    FVM_PbjFloatGrid probe = {1, 1, FVM_PBJ_GRID_NO_COORDINATE, 0.5, 0.5, 1, 1};
    {
        ShaderGridExecution prepared;
        status = loader.prepare(work, probe, 0, 0, prepared);
        if (status != FVM_OK)
        {
            return status;
        }
    }

    FVM_Object *record = 0;
    status = fvm_object_create(context, &record);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope record_root(context, record);
    record->properties["shader"] = snapshot;
    record->properties["xx"] = number(matrix.xx);
    record->properties["xy"] = number(matrix.xy);
    record->properties["yx"] = number(matrix.yx);
    record->properties["yy"] = number(matrix.yy);
    record->properties["x0"] = number(matrix.x0);
    record->properties["y0"] = number(matrix.y0);

    /* EN: Share the sampled-paint slot so existing path copies, clear, endFill
     * and lineStyle all retain or discard the descriptor at identical points.
     * RU: Общий слот стиля с выборкой сохраняет прежние границы копирования
     * пути, очистки, endFill и lineStyle. */
    Properties next = data->properties;
    next[stroke ? "lineBitmap" : "bitmap"] = object(record);
    next.erase(stroke ? "lineGradient" : "gradient");
    next["active"] = object(0);
    if (!stroke)
    {
        next["fill"] = number(1);
        next["rgb"] = number(0);
        next["alpha"] = number(100);
    }
    data->properties.swap(next);
    return FVM_OK;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}


/* EN/RU: See graphics_shader.h. / См. graphics_shader.h. */
extern "C" FVM_Result fvm_graphics_clip_shader_fill(FVM_Context *context, FVM_Object *clip,
    FVM_Object *shader, const FVM_Affine *matrix, int stroke, unsigned int swf_version)
{
    if (!context || !clip || clip->owner != context || !shader || shader->owner != context ||
        (stroke != 0 && stroke != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (swf_version < 10)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Object *data = 0;
    const FVM_Result status = state(clip, data);
    if (status != FVM_OK)
    {
        return status;
    }
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    return fvm_movieclip_shader_style(context, data, object(shader),
        matrix ? *matrix : identity, stroke != 0);
}
