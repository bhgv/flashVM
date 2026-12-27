/* Copyright (c) 2026 bhgv
 * [GC:] EN: Owner-local cooperative ShaderJob queue and lifetime.
 * RU: Кооперативная очередь и время жизни ShaderJob у владельца VM.
 */
#ifndef FVM_AVM2_SHADER_JOB_ASYNC_HPP
#define FVM_AVM2_SHADER_JOB_ASYNC_HPP
#include "native_library.hpp"

class FVM_ExecutionWorkScope; /* EN: Borrowed work budget; RU: заимствованный бюджет. */


namespace fvm_avm2
{

/* EN: Test whether this job is waiting for an owner slice.
 * RU: Проверить, ожидает ли задание порцию исполнения владельца. */
bool shader_job_pending(const FVM_Object &job);

/* [GC:] EN: Snapshot and enqueue a rooted job; no callback before return.
 * RU: Снять снимки и поставить удержанное задание в очередь без вызова AS до возврата. */
FVM_Result start_shader_job_async(FVM_Object &job);

/* [GC:] EN: Remove a queued job and its pins; no publication or completion.
 * RU: Удалить задание и удержания без публикации или завершения. */
void cancel_shader_job_async(FVM_Object &job);

/* [GC:] EN: Advance one FIFO slice on the owner, with its shared work budget.
 * A completed target is published before its typed ShaderEvent is delivered.
 * RU: Исполнить одну порцию FIFO у владельца в общем бюджете.
 * Готовая цель публикуется до доставки типизированного ShaderEvent. */
FVM_Result poll_shader_jobs(FVM_Context *context, FVM_ExecutionWorkScope &work);

/* [GC:] EN: Cancel all queued jobs on context replacement/destruction.
 * RU: Отменить все ожидающие задания при замене фильма/уничтожении контекста. */
void clear_shader_jobs(FVM_Context *context);

}
#endif
