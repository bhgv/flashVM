/* Copyright (c) 2026 bhgv
 * EN: Bounded slices of the shared finite PBJ grid, preserving absolute coordinates.
 * RU: Ограниченные порции общего конечного плана PBJ с абсолютными координатами.
 */
#include "shader_grid_execution.hpp"
#include "../core/execution_work_scope.hpp"


namespace fvm_avm2
{
namespace
{

/* EN: Track native work accounting for a single range.
 * RU: Учёт нативного бюджета одного интервала.
 */
struct SlicePoll
{
    FVM_ExecutionWorkScope &work; /* EN: Borrowed budget; RU: заимствованный бюджет. */
    size_t operations;            /* EN: Commands per sample upper bound; RU: верхняя оценка команд. */
    bool stopped;                 /* EN: Distinguish budget from numeric error; RU: отделить бюджет от числа. */

    /* EN: Borrow scope and decoded operation count for one slice.
     * RU: Заимствовать бюджет и число декодированных команд одной порции. */
    SlicePoll(FVM_ExecutionWorkScope &scope, size_t count) :
        work(scope), operations(count), stopped(false)
    {
    }
};


/* EN: Charge identical work per sample and decoded command before execution.
 * RU: Учесть одинаковый бюджет на отсчёт и декодированную команду до исполнения.
 */
FVM_Result poll(void *opaque, size_t, size_t)
{
    SlicePoll &state = *static_cast<SlicePoll *>(opaque);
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


/* EN/RU: See shader_grid_execution.hpp. / См. shader_grid_execution.hpp. */
ShaderGridExecution::ShaderGridExecution() :
    plan_(0), x_per_row_(0), y_per_column_(0), reservation_(0), total_(0), next_(0), status_(FVM_INVALID_ARGUMENT),
    attempted_(false), taken_(false)
{
}


/* EN/RU: See shader_grid_execution.hpp. / См. shader_grid_execution.hpp. */
ShaderGridExecution::~ShaderGridExecution()
{
    fvm_pbj_float_plan_destroy(plan_);
}


/* EN/RU: See shader_grid_execution.hpp. / См. shader_grid_execution.hpp. */
size_t ShaderGridExecution::remaining() const
{
    return total_ - next_;
}


/* EN/RU: See shader_grid_execution.hpp. / См. shader_grid_execution.hpp. */
size_t ShaderGridExecution::reservation() const
{
    return reservation_;
}


/* EN/RU: See shader_grid_execution.hpp. / См. shader_grid_execution.hpp. */
FVM_Result ShaderGridExecution::advance(FVM_ExecutionWorkScope &work, size_t max_samples)
{
    if (!plan_ || taken_ || !max_samples)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (status_ != FVM_OK || !remaining())
    {
        return status_;
    }
    const size_t count = max_samples < remaining() ? max_samples : remaining();
    SlicePoll state(work, info_.operation_count);
    status_ = fvm_pbj_number_grid_run_affine_range(plan_, &grid_, x_per_row_, y_per_column_, input_, info_.input_count,
        next_, count, ShaderTextures::sample, &textures_, output_.begin(),
        output_.size(), poll, &state, &next_);
    if (status_ == FVM_ERROR && !state.stopped)
    {
        status_ = FVM_INVALID_ARGUMENT;
    }
    return status_;
}


/* EN/RU: See shader_grid_execution.hpp. / См. shader_grid_execution.hpp. */
FVM_Result ShaderGridExecution::advance_mapped(FVM_ExecutionWorkScope &work,
    size_t max_samples, FVM_PbjGridCoordinateMap map, void *map_opaque,
    unsigned char *valid, size_t count)
{
    if (!plan_ || taken_ || !max_samples || !map || !valid || count != total_)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (status_ != FVM_OK || !remaining())
    {
        return status_;
    }
    const size_t samples = max_samples < remaining() ? max_samples : remaining();
    SlicePoll state(work, info_.operation_count);
    status_ = fvm_pbj_number_grid_run_mapped_range(plan_, &grid_, map, map_opaque,
        input_, info_.input_count, next_, samples, ShaderTextures::sample, &textures_,
        output_.begin(), output_.size(), valid, count, poll, &state, &next_);
    if (status_ == FVM_ERROR && !state.stopped)
    {
        status_ = FVM_INVALID_ARGUMENT;
    }
    return status_;
}


/* EN/RU: See shader_grid_execution.hpp. / См. shader_grid_execution.hpp. */
FVM_Result ShaderGridExecution::take(fvm_detail::vector<float> &output)
{
    if (!plan_ || taken_ || remaining() || status_ != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    output.swap(output_);
    taken_ = true;
    return FVM_OK;
}
}
