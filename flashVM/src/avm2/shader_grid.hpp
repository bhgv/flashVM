/* Copyright (c) 2026 bhgv
 * [GC:] EN: Shared finite PBJ grid service for jobs and filters.
 * RU: Общий конечный сервис сетки PBJ для заданий и фильтров.
 */
#ifndef FVM_AVM2_SHADER_GRID_HPP
#define FVM_AVM2_SHADER_GRID_HPP
#include "shader_grid_execution.hpp"
#include "../standard/bitmap_state.hpp"
#include "flashvm/pbj_grid.h"

namespace fvm_avm2
{

/* EN: Borrow the rooted ShaderData only during open/prepare. Transfer plan
 * ownership to a detached execution; retain arity for target publication.
 * RU: Заимствовать удержанный ShaderData лишь во время open/prepare.
 * Передать план отдельному исполнению; сохранить арность для публикации цели. */
class ShaderGrid
{
    FVM_Object *data_;      /* EN: Borrowed rooted data; RU: заимствованные удержанные данные. */
    FVM_Pbj *program_;      /* EN: Owned decoder; RU: собственный декодер. */
    FVM_PbjFloatPlan *plan_; /* EN: Owned until prepare; RU: собственный до prepare. */
    FVM_PbjFloatInfo info_;  /* EN: Retained public arity; RU: сохранённая арность. */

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

    /* [GC:] EN: Snapshot inputs/textures, reserve target and staging budget,
     * and transfer the plan into a fresh execution on success. source optionally
     * overrides the first texture; the caller retains its managed roots.
     * reserved_bytes excludes staging already admitted by the same owner.
     * Cross steps advance X per row and Y per column.
     * RU: Снять входы/текстуры, зарезервировать бюджет цели и буфера,
     * передать план свежему исполнению при успехе. source может заменить
     * первую текстуру; управляемые корни остаются у вызывающего.
     * reserved_bytes исключает уже допущенные буферы того же владельца.
     * Перекрёстные шаги меняют X по строкам и Y по столбцам. */
    FVM_Result prepare(FVM_ExecutionWorkScope &work, FVM_PbjFloatGrid &grid,
        size_t target_bytes, const FVM_BitmapState *source, ShaderGridExecution &execution, size_t reserved_bytes = 0,
        double x_per_row = 0, double y_per_column = 0);


    /* [GC:] EN: Stage inputs/output under one memory cap and execute C plan.
     * If source is supplied, bind it to the first declared texture instead of
     * the managed input, with zero outside the texture. Otherwise clamp.
     * Optional cross steps define an affine sampling grid.
     * RU: Подготовить входы/выход в общем лимите и выполнить C-план.
     * При заданном source привязать его к первой объявленной текстуре вместо
     * управляемого входа, с нулём за текстурой. Иначе прижимать к краю.
     * Необязательные перекрёстные шаги задают аффинную сетку. */
    FVM_Result run(FVM_ExecutionWorkScope &work, FVM_PbjFloatGrid &grid,
        size_t target_bytes, const FVM_BitmapState *source, fvm_detail::vector<float> &output,
        double x_per_row = 0, double y_per_column = 0);
};
}
#endif
