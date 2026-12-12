/* FlashVM: allocation-free activation links and owning postmortem state. */
#ifndef FVM_CRASH_STATE_HPP
#define FVM_CRASH_STATE_HPP /* Private crash state guard. */
#include "../details/string.hpp"
#include "../details/vector.hpp"
#include "../details/hash_table.hpp"
#include "debug_origin.h"
#include "flashvm/crash.h"

struct FVM_CrashActivation;
struct FVM_CrashReport;
struct FVM_DebugSymbols;
struct FVM_DebugImportedImage;


/* Release symbol bytes through their defining implementation. */
void fvm_debug_symbols_destroy(FVM_DebugSymbols *);

/* EN: Track source stepping across SWD and embedded ABC frames.
 * RU: Сохранять состояние шага по исходнику между кадрами SWD и ABC. */
struct FVM_SourceStep
{
    const FVM_CrashActivation *frame; /* The origin, cleared as it leaves the chain. */
    const char *path;                 /* Borrowed filename while frame is live. */
    size_t path_size;                 /* Counted filename length. */
    unsigned long module, line;       /* The catalog ID if available and original source line. */
    unsigned int depth;               /* Deepest script call considered. */
    bool armed;                       /* Wait for another mapped action. */

    FVM_SourceStep() : frame(0), path(0), path_size(0), module(0), line(0), depth(0), armed(false)
    {
    }
};

/* Report storage contains copied bytes only, never untraced managed references. */
struct FVM_CrashState
{
    bool visual_read;              /* Focus capture suppresses script-backed property lookup. */
    FVM_CrashDetail detail;        /* Natural inspection or explicit entry preservation. */
    FVM_Result preparation_status; /* Failed FORCE preservation without replacing VM execution status. */
    FVM_DebugSymbols *symbols;     /* Owned optional SWF/SWD source bundle. */
    unsigned long swf_image;       /* Identity of the context's current canonical SWF bytes. */
    fvm_detail::map<size_t, FVM_DebugOrigin> blocks; /* [GC:] Weak retained action string addresses. */
    fvm_detail::map<unsigned long, FVM_DebugImportedImage *> imports; /* Owned canonical images used by retained actions. */
    FVM_CrashMode mode;            /* Configured failure policy. */
    fvm_detail::string path;       /* Optional copied output path. */
    FVM_CrashHandler handler;      /* Borrowed synchronous debugger callback. */
    void *userdata;                /* Borrowed host debugger state. */
    FVM_CrashActivation *active;   /* Stack-owned links, valid only during execution. */
    FVM_SourceStep source_step;    /* Owner-local position for the pending source step. */
    FVM_CrashReport *report;       /* Owned immutable copied postmortem data. */
    bool busy;                     /* Prevent callback/report recursion. */
    bool propagating;              /* Preserve the deepest report during one error unwind. */
    FVM_Result diagnostic_status;  /* Capture or file-write failure independent of VM status. */


    /* Initialize the disabled diagnostic policy. */
    FVM_CrashState()
        : visual_read(false), detail(FVM_CRASH_DETAIL_NATURAL), preparation_status(FVM_OK), symbols(0), swf_image(0), mode(FVM_CRASH_NONE),
          handler(0), userdata(0), active(0), report(0), busy(false), propagating(false), diagnostic_status(FVM_OK)
    {
    }

    /* Release only copied report storage. */
    ~FVM_CrashState();

  private:

    FVM_CrashState(const FVM_CrashState &);            /* Owning state is not copyable. */
    FVM_CrashState &operator=(const FVM_CrashState &); /* Preserve unique report ownership. */
};
#endif
