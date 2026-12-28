/* Copyright (c) 2026 bhgv
 * [GC:] EN: Execute one detached finite sampled PBJ grid with a native budget.
 * RU: Выполнить отдельную конечную сетку PBJ с нативным бюджетом.
 */
#include "shader_grid.hpp"
#include "../core/pbj_work.hpp"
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
    const ByteArray *bytes = local_byte_array(context, load_slot(data.object, LibraryFirst));
    if (!bytes || bytes->data.empty())
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = charge_byte_array(work, bytes->data.size());
    if (status == FVM_OK)
    {
        status = fvm_pbj_open_diagnostic_poll(bytes->data.begin(), bytes->data.size(), &program_, 0, 0,
            fvm_pbj_owner_prepare, &work);
    }
    if (status == FVM_OK)
    {
        status = fvm_pbj_number_plan_create_profile_poll(program_,
            FVM_PBJ_NUMBER_SAMPLED | FVM_PBJ_NUMBER_ZERO_OUTPUT, &plan_, &info_, fvm_pbj_owner_prepare, &work);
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
FVM_Result ShaderGrid::prepare(FVM_ExecutionWorkScope &work, FVM_PbjFloatGrid &grid,
    size_t target_bytes, const FVM_BitmapState *source, ShaderGridExecution &execution, size_t reserved_bytes, double x_per_row, double y_per_column)
{
    if (!data_ || !plan_ || execution.attempted_)
    {
        return FVM_INVALID_ARGUMENT;
    }
    execution.attempted_ = true;
    const size_t owner_limit = byte_array_limit(data_->owner);
    if (reserved_bytes > owner_limit)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t limit = owner_limit - reserved_bytes;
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
    status = gather_shader_uniforms(*data_, program_, info_, work, grid, execution.input_);
    if (status != FVM_OK)
    {
        return status;
    }
    size_t remaining = limit - bytes - target_bytes;
    status = execution.textures_.prepare(*data_, program_, plan_, work, remaining, source);
    if (status != FVM_OK)
    {
        return status;
    }
    status = charge_byte_array(work, bytes);
    if (status != FVM_OK)
    {
        return status;
    }
    execution.output_.resize(count);
    execution.reservation_ = limit - remaining;
    execution.info_ = info_;
    execution.grid_ = grid;
    execution.x_per_row_ = x_per_row;
    execution.y_per_column_ = y_per_column;
    execution.total_ = grid.width * grid.height;
    execution.plan_ = plan_;
    execution.status_ = FVM_OK;
    plan_ = 0;
    fvm_pbj_close(program_);
    program_ = 0;
    data_ = 0;
    return FVM_OK;
}


/* EN/RU: See shader_grid.hpp. / См. shader_grid.hpp. */
FVM_Result ShaderGrid::run(FVM_ExecutionWorkScope &work, FVM_PbjFloatGrid &grid,
    size_t target_bytes, const FVM_BitmapState *source, fvm_detail::vector<float> &output, double x_per_row, double y_per_column)
{
    ShaderGridExecution execution;
    FVM_Result status = prepare(work, grid, target_bytes, source, execution, 0, x_per_row, y_per_column);
    /* EN: Synchronous calls use the identical resumable engine, preserving the
     * one caller-owned work scope and private staging across slices.
     * RU: Синхронный вызов использует тот же возобновляемый исполнитель,
     * сохраняя один бюджет вызывающего и частный буфер между порциями. */
    while (status == FVM_OK && execution.remaining())
    {
        status = execution.advance(work, 64);
    }
    return status == FVM_OK ? execution.take(output) : status;
}
}
