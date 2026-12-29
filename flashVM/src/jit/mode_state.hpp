/* FlashVM: context-owned execution policy and bounded process-local code cache. */
#ifndef FVM_EXECUTION_MODE_STATE_HPP
#define FVM_EXECUTION_MODE_STATE_HPP /* Execution state guard. */
#include "flashvm/execution_mode.h"
#include "flashvm/debug.h"
#include "../details/vector.hpp"
#include "../details/hash_table.hpp"
#include "../details/string.hpp"
#include "../core/debug_origin.h"
#include "../core/debug_condition.hpp"
#include <cstring>

/* Owner callback at a rooted action boundary. Return an error to cancel execution. */
typedef FVM_Result (*FVM_DebugCheckpointProbe)(void *state, bool &pause);
typedef fvm_detail::map<fvm_detail::string, fvm_detail::vector<unsigned long> > FVM_DebugPoints;
typedef fvm_detail::map<unsigned long, FVM_DebugCondition> FVM_AbcDebugLines; /* Points in one exact ABC source path. */
typedef fvm_detail::map<fvm_detail::string, FVM_AbcDebugLines> FVM_AbcDebugPoints; /* Owned ABC source paths. */


/* No managed references: graph transfer retains the destination context's own policy. */
struct FVM_ExecutionModeState
{
    FVM_DebugPoints breakpoints;                   /* Owned body names and exact offsets. */
    FVM_AbcDebugPoints abc_source_points;          /* Owned conditions by ABC source path and line. */
    FVM_DebugBreakpointHandler breakpoint_handler; /* Borrowed synchronous host debugger. */
    FVM_DebugCheckpointProbe breakpoint_probe;     /* Optional pause/cancel mailbox check. */
    void *breakpoint_probe_data;                    /* Borrowed host mailbox under its own synchronization. */
    void *breakpoint_data;                         /* Borrowed debugger state on the owning VM thread. */
    const FVM_Value *breakpoint_return; /* Rooted return operand borrowed only inside a debugger callback. */
    bool breakpoint_busy;                          /* Prevent recursive callback dispatch. */
    bool breakpoint_step;                          /* Stop once at the next AVM1 action. */
    unsigned int breakpoint_depth;                  /* Deepest script call allowed for the next stop. */
    FVM_ExecutionMode mode;     /* Requested mode; diagnostics can temporarily force interpretation. */
    unsigned int flags;         /* Opt-in replay policy. */
    unsigned int replay_depth;  /* Suppresses recursive retries and native reentry during replay. */
    FVM_ExecutionLogger logger; /* Borrowed host callback, or null for stderr. */
    void *logger_data;          /* Borrowed host callback state. */
    FVM_ExecutionStats stats;   /* Lightweight counters; no per-instruction native logging. */
    unsigned long abc_register_regions; /* Native AVM2 forward fragments included in stats.native_entries. */
    fvm_detail::map<fvm_detail::string, FVM_JitCode *> cache; /* Owned source keys and code/null negatives. */
    size_t cache_bytes;                                       /* Total emitted bytes owned by the automatic cache. */
    size_t cache_key_bytes;                                   /* Total copied key bytes, including terminators. */
    const fvm_detail::vector<fvm_detail::string> *native_pool;
    /* Borrowed prepared constant-pool snapshot during a native body; no GC edges. */
    const FVM_DebugOrigin *native_origin; /* Borrowed source span of the current native invocation. */
    /* The build profile seeds each context; explicit entry/runtime options still take priority. */
    FVM_ExecutionModeState()
        : breakpoint_handler(0), breakpoint_probe(0), breakpoint_probe_data(0), breakpoint_data(0),
          breakpoint_return(0), breakpoint_busy(false), breakpoint_step(false), breakpoint_depth(0), mode(
#if defined(JIT) && JIT
                                                                                 FVM_EXECUTION_JIT
#else
                                                                                 FVM_EXECUTION_MANUAL
#endif
                                                                                 ),
          flags(0), replay_depth(0), logger(0), logger_data(0), abc_register_regions(0),
          cache_bytes(0), cache_key_bytes(0), native_pool(0),
          native_origin(0)
    {
        std::memset(&stats, 0, sizeof(stats));
        stats.struct_size = sizeof(stats);
    }
    /* Context shutdown occurs only after every active call has returned. */
    ~FVM_ExecutionModeState();

  private:

    /* A context code cache has unique mapping ownership. */
    FVM_ExecutionModeState(const FVM_ExecutionModeState &);
    /* Copying executable ownership would permit double release. */
    FVM_ExecutionModeState &operator=(const FVM_ExecutionModeState &);
};
#endif
