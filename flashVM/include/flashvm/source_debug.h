/* FlashVM: SWF/SWD source files and cold-path bytecode-to-source lookup. */
#ifndef FLASHVM_SOURCE_DEBUG_H
#define FLASHVM_SOURCE_DEBUG_H /* Public source debugger API guard. */
#include "value.h"
#ifdef __cplusplus
extern "C"
{
#endif
/* Borrowed source view. ABC paths are borrowed from the live movie activation. */
typedef struct FVM_DebugSourcePosition
{
    unsigned long module_id; /* Script selector in the SWD catalog, or zero for embedded ABC. */
    const char *source;      /* Counted source label; qualified if needed to distinguish files. */
    size_t source_size;      /* Filename byte length. */
    unsigned long line;      /* One-based source line. */
    const char *line_text;   /* Borrowed line bytes without CR/LF, or null when unavailable. */
    size_t line_size;        /* Current line byte length. */
} FVM_DebugSourcePosition;


/* Decode FWS/CWS and attach one matching FWD6--8 SWD bundle atomically, outside execution.
     * DebugID must exist and match. Replaces only the bundle for these canonical
     * SWF bytes, or adds another bundle. Opens no files and performs no network I/O.
     * Unknown records return UNSUPPORTED; malformed/ambiguous source data is never guessed. */
FVM_API FVM_Result fvm_debug_load_swd(FVM_Context *, const void *swf, size_t swf_size,
                                      const void *swd, size_t swd_size);


/* Remove all attached bundles outside execution. */
FVM_API FVM_Result fvm_debug_clear_symbols(FVM_Context *);


/* Number of source files embedded in all attached bundles. */
FVM_API FVM_Result fvm_debug_source_count(FVM_Context *, size_t *);


/* Borrow one source file, its catalog selector, label and original content. */
FVM_API FVM_Result fvm_debug_source_at(FVM_Context *, size_t, unsigned long *module_id,
                                       const char **name, size_t *name_size, const char **text,
                                       size_t *text_size);


/* Cold lookup accepts copied AVM1 bodies, so interpreter and JIT share the same mapping.
     * Identical bodies with conflicting locations return NOT_FOUND; work limits return UNSUPPORTED.
     */
FVM_API FVM_Result fvm_debug_source_position(FVM_Context *, const void *body, size_t body_size,
                                             unsigned long offset, FVM_DebugSourcePosition *);


/* Current execution position while inside a debugger/breakpoint callback or a native host call.
     */
FVM_API FVM_Result fvm_debug_current_source(FVM_Context *, FVM_DebugSourcePosition *);


/* Set or clear all mapped action starts for an exact SWD module and one-based line.
 * The owner may call this while stopped or between calls. A line with no mapping
 * returns NOT_FOUND. Replacing/clearing the symbols removes these breakpoints. */
FVM_API FVM_Result fvm_debug_set_source_breakpoint(FVM_Context *, unsigned long module_id,
                                                   unsigned long line, int enabled);

/* EN: Set a line point for an exact ABC debugfile path on the owning VM thread.
 * RU: Установить точку по точному пути debugfile ABC в потоке-владельце VM. */
FVM_API FVM_Result fvm_debug_set_abc_source_breakpoint(FVM_Context *, const char *path, unsigned long line, int enabled);


#define FVM_DEBUG_CONDITION_MAX 256U /* Maximum counted UTF-8 bytes in one expression. */


/* EN: Set an owner-thread point for the exact ABC path and one-based source line.
 * Parse the counted condition before replacing an existing point. Size zero
 * installs an unconditional point. Clear with fvm_debug_set_abc_source_breakpoint.
 * RU: Установить в потоке владельца точку по точному пути ABC и строке от единицы.
 * Разобрать условие заданной длины до замены точки. Нулевой размер устанавливает
 * обычную точку. Удалить через fvm_debug_set_abc_source_breakpoint. */
FVM_API FVM_Result fvm_debug_set_abc_source_condition(FVM_Context *, const char *path, unsigned long line,
    const char *expression, size_t size);


/* EN: Set a source point restricted by a parsed data condition. An invalid expression
 * leaves any existing point unchanged. Size zero installs an unconditional point.
 * RU: Установить точку исходника с условием по данным. Ошибка разбора сохраняет
 * прежнюю точку. Нулевой размер устанавливает обычную точку. */
FVM_API FVM_Result fvm_debug_set_source_condition(FVM_Context *, unsigned long module_id,
    unsigned long line, const char *expression, size_t size);


/* At a breakpoint, request the next mapped source line. Pass 1 to step over
 * deeper frames or 0 to step into calls. Explicit breakpoints still stop. */
FVM_API FVM_Result fvm_debug_step_source(FVM_Context *, int step_over);


/* Resolve a live register's SWD or ABC name at a bytecode offset, without forcing a spill. */
FVM_API FVM_Result fvm_debug_register_name(FVM_Context *, const void *body, size_t body_size,
                                           unsigned long offset, unsigned int reg,
                                           const char **name, size_t *name_size);
#ifdef __cplusplus
}
#endif
#endif
