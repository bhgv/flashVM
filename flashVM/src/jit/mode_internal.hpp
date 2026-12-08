/* FlashVM: execution selection and interpreter diagnostic bridges. */
#ifndef FVM_EXECUTION_MODE_INTERNAL_HPP
#define FVM_EXECUTION_MODE_INTERNAL_HPP /* Internal runtime policy interface guard. */
#include "../core/runtime.hpp"


/* EN: Query the presence of registered offsets. / RU: Проверить наличие зарегистрированных смещений. */
bool fvm_debug_has_breakpoints(FVM_Context *, const fvm_detail::string &);


/* Dispatch only from the interpreter, after normal source mapping/checkpoint accounting. */
FVM_Result fvm_debug_breakpoint_poll(FVM_Context *, const FVM_Value *returned);


/* EN: Set the owner's optional pause/cancel probe on an already configured debugger.
 * RU: Установить проверку паузы и отмены у уже настроенного отладчика. */
void fvm_debug_set_checkpoint_probe(FVM_Context *, FVM_DebugCheckpointProbe, void *);


/* EN: Arm a stop in a caller, or return NOT_FOUND when the current frame has no caller.
 * RU: Запросить остановку в вызывающем кадре либо вернуть NOT_FOUND на верхнем уровне. */
FVM_Result fvm_debug_finish_action(FVM_Context *);


/* Diagnostic replay overrides the requested policy until all retry calls return. */
FVM_ExecutionMode fvm_execution_effective_mode(FVM_Context *);


/* Find/compile an automatic body; null code means safe interpreter fallback. */
FVM_Result fvm_execution_select_code(FVM_Context *, const void *, size_t, FVM_JitCode **);
/* Try a validated root/frame body; bounded framing is retained during diagnostic replay. */
FVM_Result fvm_execution_try_root(FVM_Context *context, const void *source, size_t size, FVM_Object *receiver,
    bool *handled, bool bounded = false, const FVM_DebugOrigin *origin = 0);


/* Emit a step event only during diagnostic replay; the ordinary native path remains quiet. */
void fvm_execution_trace_step(FVM_Context *, unsigned long);


/* Retry a whole script with fresh activation, then restore the original exception and budget. */
void fvm_execution_replay_function(FVM_Context *,
                                   const fvm_detail::string &,
                                   const FVM_ScriptFunction &,
                                   unsigned int,
                                   const FVM_Value *,
                                   FVM_Object *,
                                   FVM_Object *,
                                   FVM_Object *,
                                   FVM_Object *,
                                   unsigned long);
#endif
