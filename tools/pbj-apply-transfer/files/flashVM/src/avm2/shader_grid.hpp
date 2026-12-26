/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shared finite PBJ grid service for jobs and filters.
 * RU: Общий конечный сервис сетки PBJ для заданий и фильтров.
 */
#ifndef FVM_AVM2_SHADER_GRID_HPP
#define FVM_AVM2_SHADER_GRID_HPP
#include "shader_job_texture.hpp"
#include "../standard/bitmap_state.hpp"
#include "flashvm/pbj_grid.h"

namespace fvm_avm2
{

/* EN: Borrow ShaderData from the caller-rooted Shader throughout this run.
 * Own the C program and plan; no output is exposed before complete execution.
 * RU: Заимствовать ShaderData удержанного вызывающим Shader на время работы.
 * Владеть C-программой и планом; не выдавать выход до завершения исполнения. */
class ShaderGrid
{
    FVM_Object *data_;
    FVM_Pbj *program_;
    FVM_PbjFloatPlan *plan_;
    FVM_PbjFloatInfo info_;

    ShaderGrid(const ShaderGrid &);
    ShaderGrid &operator=(const ShaderGrid &);

  public:

    ShaderGrid();
    ~ShaderGrid();

    /* [GC:] EN: Read private program bytes and compile the common sampled plan.
     * RU: Прочитать приватные байты программы и создать общий план выборки. */
    FVM_Result open(FVM_Context *context, const FVM_Value &shader, FVM_ExecutionWorkScope &work);

    const FVM_PbjFloatInfo &info() const { return info_; }

    /* EN: Bound the grid count and return it without multiplication overflow.
     * RU: Ограничить число ячеек сетки и вернуть его без переполнения. */
    FVM_Result cell_count(const FVM_PbjFloatGrid &grid, size_t limit, size_t &count) const;

    /* [GC:] EN: Stage inputs/output under one memory cap and execute C plan.
     * If source is supplied, bind it to the first declared texture instead of
     * the managed input, with zero outside the texture. Otherwise clamp.
     * RU: Подготовить входы/выход в общем лимите и выполнить C-план.
     * При заданном source привязать его к первой объявленной текстуре вместо
     * управляемого входа, с нулём за текстурой. Иначе прижимать к краю. */
    FVM_Result run(FVM_ExecutionWorkScope &work, FVM_PbjFloatGrid &grid,
        size_t target_bytes, const FVM_BitmapState *source, fvm_detail::vector<float> &output);
};
}
#endif
