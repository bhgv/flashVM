/* Copyright (c) 2026 bhgv
 * [GC:] EN: Finite-float ShaderJob over the common C grid API.
 * RU: ShaderJob конечных float поверх общего C API сетки.
 */
#ifndef FVM_AVM2_SHADER_JOB_HPP
#define FVM_AVM2_SHADER_JOB_HPP
#include "native_library.hpp"

namespace fvm_avm2
{
/* EN: Identify fixed fields and method arity. / RU: Распознать поля и арность. */
bool shader_job_property(const FVM_Value &name);
size_t shader_job_arity(const FVM_Value &name);

/* [GC:] EN: Constructor and typed field access. / RU: Конструктор и типизированные поля. */
FVM_Result construct_shader_job(FVM_Context *context, size_t count,
                               const FVM_Value *args, FVM_Value &out);
FVM_Result read_shader_job(FVM_Object &job, const FVM_Value &name, FVM_Value &out);
FVM_Result write_shader_job(FVM_Object &job, const FVM_Value &name, const FVM_Value &value);

/* [GC:] EN: Synchronous or queued start/cancel; caller keeps receiver and args rooted.
 * RU: Синхронные или отложенные start/cancel; вызывающий удерживает получателя и аргументы. */
FVM_Result call_shader_job(FVM_Object &job, const FVM_Value &name, size_t count,
                          const FVM_Value *args, FVM_Value &out);

/* [GC:] EN: Render an admitted job transactionally into a raw or bitmap target.
 * RU: Транзакционно исполнить допущенное задание в числовую или растровую цель. */
FVM_Result run_shader_job(FVM_Object &job);
}
#endif
