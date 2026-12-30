/* Copyright (c) 2026 bhgv
 * [GC:] EN: Own and reap native preview threads outside the display owner's turns.
 * RU: Владеть потоками предпросмотра и завершать их вне тактов отображения.
 */
#ifndef FVM_PREVIEW_JOBS_HPP
#define FVM_PREVIEW_JOBS_HPP

#include "../../../ports/thread_port.h"

struct FVM_PreviewJobs;
struct FVM_Runtime;
struct FVM_Object;


/* EN: Start a guest for runtime. run owns data through the call on success;
 * on failure the caller retains it. No execution or join on the caller.
 * RU: Запустить гостя для runtime. При успехе run владеет data до возврата,
 * при отказе data остаётся у вызывающего. Гость исполняется и завершается отдельно. */
bool fvm_preview_start(FVM_Runtime &runtime, FVM_PortThreadFn run, void *data);


/* EN: Join the reaper during runtime teardown, after all handles were closed.
 * RU: Дождаться потока завершения при удалении runtime после закрытия дескрипторов. */
void fvm_preview_jobs_destroy(FVM_PreviewJobs *jobs);


/* [GC:] EN: Match the native Test or Debug holder destructor for worker retirement.
 * RU: Проверить функцию освобождения дескриптора Test или Debug в потоке GC. */
bool fvm_preview_leaf_release(const FVM_Object &object);
bool fvm_debug_preview_leaf_release(const FVM_Object &object);

#endif
