/* Copyright (c) 2026 bhgv
 * [GC:] EN: One prepared ShaderJob, shared by synchronous and queued execution.
 * RU: Одно подготовленное задание ShaderJob для синхронного исполнения и очереди.
 */
#ifndef FVM_AVM2_SHADER_JOB_RUN_HPP
#define FVM_AVM2_SHADER_JOB_RUN_HPP
#include "shader_grid_execution.hpp"


namespace fvm_avm2
{

/* EN: Own the detached plan, borrow the target until publication. The caller
 * must keep the actual target rooted, even after the job's fields change.
 * RU: Владеть отдельным планом, заимствовать цель до публикации. Вызывающий
 * удерживает настоящую цель даже после изменения полей задания. */
class ShaderJobRun
{
    ShaderGridExecution execution_; /* EN: Detached plan; RU: отдельный план. */
    FVM_Value target_;              /* EN: Borrowed target; RU: заимствованная цель. */
    size_t width_;                  /* EN: Admitted width; RU: допущенная ширина. */
    size_t height_;                 /* EN: Admitted height; RU: допущенная высота. */
    unsigned int channels_;         /* EN: Output arity; RU: арность выхода. */
    size_t total_;                  /* EN: Sample count; RU: количество отсчётов. */

    ShaderJobRun(const ShaderJobRun &);
    ShaderJobRun &operator=(const ShaderJobRun &);

  public:

    /* EN: Initialize an empty run. / RU: Инициализировать пустое исполнение. */
    ShaderJobRun();

    /* [GC:] EN: Validate a rooted job and snapshot its program and inputs.
     * reserved_bytes describes other queued staging; return a typed admission
     * error or a native budget/allocation error.
     * RU: Проверить удержанное задание и снять программу и входы.
     * reserved_bytes описывает буферы других заданий; вернуть типизированную
     * ошибку допуска либо нативную ошибку бюджета/памяти. */
    FVM_Result prepare(FVM_Object &job, FVM_ExecutionWorkScope &work, size_t reserved_bytes = 0);

    /* EN: Execute up to count samples, with private output and terminal errors.
     * RU: Исполнить до count отсчётов, с частным выходом и окончательными ошибками. */
    FVM_Result advance(FVM_ExecutionWorkScope &work, size_t count);

    /* EN: Number of remaining samples. / RU: Число оставшихся отсчётов. */
    size_t remaining() const;

    /* EN: Admitted staging reservation. / RU: Допущенный резерв буферов. */
    size_t reservation() const;

    /* EN: Fraction computed, excluding publication. / RU: Доля вычислений без публикации. */
    double progress() const;

    /* EN: Return the originally admitted target, borrowed.
     * RU: Вернуть исходную допущенную цель, заимствованную. */
    const FVM_Value &target() const;

    /* [GC:] EN: Revalidate target, transfer output once and publish atomically.
     * RU: Повторно проверить цель, передать выход один раз и опубликовать целиком. */
    FVM_Result publish(FVM_Context *context, FVM_ExecutionWorkScope &work);
};

}
#endif
