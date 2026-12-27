/* Copyright (c) 2026 bhgv
 * EN: Detached, resumable shader grid execution with private staging.
 * RU: Отдельное возобновляемое исполнение сетки шейдера с частным буфером.
 */
#ifndef FVM_AVM2_SHADER_GRID_EXECUTION_HPP
#define FVM_AVM2_SHADER_GRID_EXECUTION_HPP

#include "shader_job_texture.hpp"
#include "flashvm/pbj_number_plan.h"


namespace fvm_avm2
{

/* EN: Own the compiled C plan, copied uniforms, detached textures and private
 * output. No managed object or caller memory is retained after preparation.
 * Advance on one owner at a time; it may be suspended between calls.
 * RU: Владеть C-планом, копиями параметров, снимками текстур и частным выходом.
 * После подготовки нет управляемых объектов и памяти вызывающего.
 * Исполнять одним владельцем за раз; между вызовами допустима приостановка.
 */
class ShaderGridExecution
{
    friend class ShaderGrid;

    FVM_PbjFloatPlan *plan_;                 /* EN: Owned plan; RU: собственный план. */
    FVM_PbjFloatInfo info_;                  /* EN: Input/output arity and work; RU: арности и работа. */
    FVM_PbjFloatGrid grid_;                  /* EN: Absolute geometry; RU: абсолютная геометрия. */
    double x_per_row_;            /* EN: Cross-step X each row; RU: приращение X по строкам. */
    double y_per_column_;         /* EN: Cross-step Y each column; RU: приращение Y по столбцам. */
    double input_[FVM_PBJ_FLOAT_INPUTS];     /* EN: Stable numeric inputs; RU: стабильные входы. */
    ShaderTextures textures_;                /* EN: Detached textures; RU: снимки текстур. */
    fvm_detail::vector<float> output_;       /* EN: Private staging; RU: частный буфер. */
    size_t reservation_;                    /* EN: Staging reservation; RU: резерв буферов. */
    size_t total_;                           /* EN: Total samples; RU: полный объём отсчётов. */
    size_t next_;                            /* EN: Next absolute sample; RU: следующий абсолютный отсчёт. */
    FVM_Result status_;                      /* EN: Terminal execution error or OK; RU: итоговая ошибка или OK. */
    bool attempted_;                         /* EN: One preparation attempt; RU: одна попытка подготовки. */
    bool taken_;                             /* EN: Output already transferred; RU: выход передан. */

    ShaderGridExecution(const ShaderGridExecution &);
    ShaderGridExecution &operator=(const ShaderGridExecution &);

public:

    /* EN: Initialize an empty, unprepared execution.
     * RU: Инициализировать пустое неподготовленное исполнение. */
    ShaderGridExecution();

    /* EN: Release plan and private snapshots, including unfinished staging.
     * RU: Освободить план и снимки, включая незавершённый буфер. */
    ~ShaderGridExecution();

    /* EN: Return number of samples still to execute, not cells.
     * RU: Вернуть количество ещё не исполненных отсчётов, не ячеек. */
    size_t remaining() const;

    /* EN: Admitted staging, including texture cells and future target copy.
     * RU: Допущенные буферы, включая ячейки текстур и будущую копию цели. */
    size_t reservation() const;

    /* EN: Execute up to a positive max_samples with the caller's work budget.
     * Errors are terminal; progress and staging stay internal.
     * RU: Исполнить до положительного max_samples в бюджете вызывающего.
     * Ошибка окончательна; прогресс и буфер остаются внутренними. */
    FVM_Result advance(FVM_ExecutionWorkScope &work, size_t max_samples);

    /* EN: Advance an absolute range with a borrowed coordinate map and full
     * byte visibility mask. Caller reserves mask memory during prepare and
     * retains identical map/mask across ranges; nothing is retained by VM.
     * RU: Продвинуть диапазон с заимствованным отображением координат и
     * полной байтовой маской видимости. Вызывающий учитывает память маски
     * при prepare, сохраняет отображение/маску между порциями; VM их не хранит. */
    FVM_Result advance_mapped(FVM_ExecutionWorkScope &work, size_t max_samples,
        FVM_PbjGridCoordinateMap map, void *map_opaque, unsigned char *valid, size_t count);


    /* EN: Transfer the completed output once; destination unchanged otherwise.
     * RU: Передать завершённый выход один раз, иначе не менять назначение. */
    FVM_Result take(fvm_detail::vector<float> &output);
};

}
#endif
