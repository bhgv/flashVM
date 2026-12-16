/* FlashVM: borrowed activation metadata; no per-instruction local-value capture. */
#ifndef FVM_CRASH_INTERNAL_HPP
#define FVM_CRASH_INTERNAL_HPP /* Internal diagnostic frame guard. */
#include "runtime.hpp"
#include "flashvm/source_debug.h"

struct FVM_DebugSourceData;

/* [GC:] Views borrow values already retained by the ordinary invocation roots.
 * Diagnostic callbacks cannot collect; persistent reports contain only copied bytes. */
struct FVM_CrashActivation
{
    FVM_CrashActivation *previous;      /* Suspended caller link. */
    const fvm_detail::string *name;     /* Borrowed call label. */
    const unsigned char *source;        /* Borrowed immutable AVM1 or ABC bytecode. */
    size_t source_size;                 /* Source body size. */
    const FVM_DebugOrigin *block_origin; /* Borrowed exact range for a stored root action block. */
    mutable size_t source_origin;       /* SWF byte offset or sentinel, cached by the frame's owner. */
    mutable const FVM_DebugSourceData *source_image; /* Cached canonical map borrowed from the active catalog. */
    const void *source_data;            /* Optional borrowed embedded bytecode source map. */
    FVM_Result (*embedded_source)(const void *, unsigned long, FVM_DebugSourcePosition *); /* Bytecode position lookup. */
    FVM_Result (*embedded_register)(const void *, unsigned long, unsigned int, const char **, size_t *, bool *); /* Named slot and storage lookup. */
    unsigned int embedded_register_limit; /* Exclusive upper bound of named slots. */
    bool source_mark;                   /* This embedded instruction starts a source line. */
    unsigned int argc;                  /* Supplied arguments, independent of parameter binding mutation. */
    const FVM_Value *argv;              /* [GC:] Existing rooted invocation arguments. */
    FVM_Object *activation;             /* [GC:] Existing rooted local activation, if available. */
    const FVM_Object *callee;           /* [GC:] Rooted script Function for an anonymous binding lookup. */
    const FVM_Object *receiver;         /* [GC:] Rooted call receiver, if supplied. */
    const FVM_Object *base_clip;        /* [GC:] Rooted AVM1 target for this invocation. */
    const FVM_Value *registers;         /* [GC:] Borrowed rooted register bank. */
    unsigned int register_count;        /* Existing register-bank size. */
    const void *machine;                /* Borrowed RX mapping while active. */
    size_t machine_size;                /* Native payload size. */
    const FVM_ScriptFunction *function; /* Borrowed immutable formal/register metadata. */
    bool forced;                        /* Entry copies were retained successfully in FORCE mode. */
    bool external;                      /* Host-owned native attachment, distinct from generated code. */
    bool jit;                           /* Actual body engine. */
    unsigned long offset;               /* Caller offset frozen on nested entry. */
    unsigned long line;                 /* Caller mapped line frozen on nested entry. */
};


/* Link borrowed activation metadata; explicit FORCE mode also owns rooted entry copies. */
class FVM_CrashScope
{
    FVM_Context *context_;                             /* Owning execution context. */
    bool linked_;                                      /* Disabled/block scopes do not touch the chain. */
    fvm_detail::vector<FVM_Value> arguments_;          /* [GC:] Explicit FORCE copies of supplied values. */
    fvm_detail::vector<fvm_detail::string> strings_;   /* Owned FORCE argument text, never GC-owned. */
    FVM_GCRootFrame argument_roots_;                   /* [GC:] Retain forced copies across collecting callbacks. */
    bool rooted_;                                      /* Whether argument_roots_ is linked. */
    FVM_CrashActivation frame_;                        /* Borrowed metadata record valid for this stack scope. */
    FVM_CrashScope(const FVM_CrashScope &);            /* Stack ownership cannot be copied. */
    FVM_CrashScope &operator=(const FVM_CrashScope &); /* Preserve stack link lifetime. */

  public:

    /* Publish metadata only when diagnostics are enabled; reset unwind state at new entries. */
    FVM_CrashScope(FVM_Context *,
                   const fvm_detail::string *,
                   const void *,
                   size_t,
                   unsigned int = 0,
                   const FVM_Value * = 0,
                   FVM_Object * = 0,
                   bool = true,
                   const FVM_DebugOrigin * = 0);
    /* Restore the suspended link on every return/exception path. */
    ~FVM_CrashScope();

    /* EN: Borrow the published frame while this scope is live.
     * RU: Заимствовать кадр на время жизни области. */
    FVM_CrashActivation *frame() { return linked_ ? &frame_ : 0; }
};


/* Capture first-chance VM failures without replacing execution status or throwing. */
void fvm_crash_failure(FVM_Context *, FVM_Result);


/* Check enabled SWD breakpoints and a pending line step at this rooted action. */
bool fvm_debug_source_stop(FVM_Context *, const FVM_Value *returned);


/* EN: Use the context's active frame and the child body's relative byte offset
 * and length to resolve its declaration. Return an empty hint if unresolved.
 * RU: Найти объявление по активному кадру контекста, смещению и длине тела
 * вложенной функции в байтах. Вернуть пустую привязку, если позиция неизвестна. */
FVM_DebugOrigin fvm_debug_child_origin(FVM_Context *context, size_t offset, size_t size);


/* EN: On the owning thread, map the retained frame's action offset using the
 * context's SWD. With own_body, exclude lines in inner function definitions.
 * On success, out borrows text from the installed symbols.
 * RU: В потоке-владельце сопоставить смещение действия указанного кадра по
 * карте SWD контекста. При own_body пропустить строки тел вложенных функций.
 * При успехе out заимствует текст из загруженных символов. */
FVM_Result fvm_debug_frame_source(const FVM_Context *context, const FVM_CrashActivation *frame,
                                  unsigned long offset, FVM_DebugSourcePosition *out, bool own_body = false);

/* Disarm a line step after any stop or when choosing action stepping. */
void fvm_debug_source_step_clear(FVM_Context *);


/* Drop the borrowed step origin before this activation leaves the stack. */
void fvm_debug_source_frame_finished(FVM_Context *, const FVM_CrashActivation *);
#endif
