/* Copyright (c) 2026 bhgv
 * [GC:] EN: Execute one detached finite sampled PBJ grid with a native budget.
 * RU: Выполнить отдельную конечную сетку PBJ с нативным бюджетом.
 */
#include "shader_grid.hpp"
#include "flashvm/pbj_number_plan.h"
#include "shader_job_uniforms.hpp"
#include "activation.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Charge the same active native budget per sample and decoded operation.
 * RU: Учитывать отсчёт и декодированные команды в едином нативном бюджете. */
struct Poll
{
    FVM_ExecutionWorkScope &work;
    size_t operations;
    bool stopped;

    Poll(FVM_ExecutionWorkScope &scope, size_t count) : work(scope), operations(count), stopped(false)
    {
    }
};


/* EN: Report cancellation or budget failure before committing a sample.
 * RU: Сообщить об отмене или исчерпании бюджета до записи отсчёта. */
FVM_Result poll(void *opaque, size_t, size_t)
{
    Poll &state = *static_cast<Poll *>(opaque);
    for (size_t i = 0; i <= state.operations; ++i)
    {
        const FVM_Result status = state.work.step();
        if (status != FVM_OK)
        {
            state.stopped = true;
            return status;
        }
    }
    return FVM_OK;
}
}


/* EN: Initialize an unopened plan. / RU: Инициализировать неоткрытый план. */
ShaderGrid::ShaderGrid() : data_(0), program_(0), plan_(0)
{
}


/* EN: Release native allocations in dependency order.
 * RU: Освободить нативные выделения в порядке зависимостей. */
ShaderGrid::~ShaderGrid()
{
    fvm_pbj_float_plan_destroy(plan_);
    fvm_pbj_close(program_);
}


/* EN/RU: See shader_grid.hpp. / См. shader_grid.hpp. */
FVM_Result ShaderGrid::open(FVM_Context *context, const FVM_Value &shader, FVM_ExecutionWorkScope &work)
{
    if (program_ || library_value_id(context, shader) != NativeShader)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Value data = load_slot(shader.object, LibraryFirst);
    if (library_value_id(context, data) != NativeShaderData)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const ByteArray *bytes = byte_array(context, load_slot(data.object, LibraryFirst));
    if (!bytes || bytes->data.empty())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = charge_byte_array(work, bytes->data.size());
    if (status == FVM_OK)
    {
        status = fvm_pbj_open(bytes->data.begin(), bytes->data.size(), &program_, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_pbj_number_plan_create(program_, 1, &plan_, &info_);
    }
    if (status == FVM_OK)
    {
        data_ = data.object;
    }
    return status;
}


/* EN/RU: See shader_grid.hpp. / См. shader_grid.hpp. */
FVM_Result ShaderGrid::cell_count(const FVM_PbjFloatGrid &grid, size_t limit, size_t &count) const
{
    if (!plan_ || !grid.width || !grid.height || !info_.output_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (grid.width > limit / grid.height ||
        grid.width * grid.height > limit / (sizeof(float) * info_.output_count))
    {
        return FVM_OUT_OF_MEMORY;
    }
    count = grid.width * grid.height * info_.output_count;
    return FVM_OK;
}


/* EN/RU: See shader_grid.hpp. / См. shader_grid.hpp. */
FVM_Result ShaderGrid::run(FVM_ExecutionWorkScope &work, FVM_PbjFloatGrid &grid,
    size_t target_bytes, const FVM_BitmapState *source, fvm_detail::vector<float> &output)
{
    if (!data_)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t limit = byte_array_limit(data_->owner);
    size_t count = 0;
    FVM_Result status = cell_count(grid, limit, count);
    if (status != FVM_OK)
    {
        return status;
    }
    const size_t bytes = count * sizeof(float);
    if (target_bytes > limit - bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    double inputs[FVM_PBJ_FLOAT_INPUTS];
    status = gather_shader_uniforms(*data_, program_, info_, work, grid, inputs);
    if (status != FVM_OK)
    {
        return status;
    }
    ShaderTextures textures;
    status = textures.prepare(*data_, program_, plan_, work, limit - bytes - target_bytes, source);
    if (status != FVM_OK)
    {
        return status;
    }
    status = charge_byte_array(work, bytes);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<float> staged(count);
    Poll state(work, info_.operation_count);
    status = fvm_pbj_number_grid_run(plan_, &grid, inputs, info_.input_count,
        ShaderTextures::sample, &textures, staged.begin(), staged.size(), poll, &state, 0);
    if (status == FVM_ERROR && !state.stopped)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (status == FVM_OK)
    {
        output.swap(staged);
    }
    return status;
}
}
