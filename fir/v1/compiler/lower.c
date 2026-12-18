/* Copyright (c) 2026 bhgv
 * EN: Own the state of one serialized source lowering and compose its stages.
 * RU: Владеть состоянием одного последовательного понижения и связывать его стадии.
 */
#include "lower.h"
#include "fir_number.h"
#include "source_project.h"
#include "source_metadata.h"
#include "source_abc_flow.h"
#include "source_asinc.h"
#include "source_enumeration.h"
#include "source_marked.h"
#include "source_switch.h"
#include "fir_abc_display.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <math.h>
#include <float.h>
#include <stdint.h>
#include <inttypes.h>


/* Borrowed output stream and copied source position; released after parsing. */
static FILE *destination;
static SourceMark location;


/* Complete consumed spelling; overlong input is rejected before copying. */
static char token[256];


/* Numeric mode, next SSA number, sticky first-error state and selected language. */
static int integer_mode, serial, failed, profile;
static char module_name[256];


/* One bounded source-profile declaration, with a canonical type or named edge. */
typedef struct
{
    char name[256];    /* Copied bounded scanner token, never an input pointer. */
    FirType type;      /* Canonical type, or T_VOID until its named edge resolves. */
    char target[256];  /* Copied RHS identifier; empty for a primitive target. */
    SourceMark origin; /* Exact RHS token for missing-name/cycle diagnostics. */
    int scope;         /* File=0, module=1, or a lexical body scope>=2. */
} SourceAlias;

static SourceAlias aliases[SOURCE_ALIAS_MAX]; /* Parser-owned bounded declaration prefix. */
static unsigned int alias_total;              /* All declarations this request, including retired blocks. */
static unsigned int alias_floor[65];          /* Active alias prefix saved at each lexical value scope. */
static unsigned int alias_count;              /* Active prefix; retired block entries are removed. */
static int alias_scope;                       /* File=0, module=1, lexical body scopes>=2. */
static char alias_header[256];                /* Pending declaration name, independent of RHS capture. */
static char alias_target[256];                /* Pending RHS token; cleared at every declaration header. */
static SourceMark alias_target_origin;        /* Source position of the pending named edge. */
static SourceMark alias_origin;               /* Diagnostic location of the pending header. */


/* Last-write SSA hints and initialization facts; cell-backed hints are never
 * emitted directly. source_config resets the live translation-unit prefix. */
static char names[256][256];
static int bindings[256], immutable[256], name_count, source_line;


/* Retired lexical bindings are never reused during one bounded translation unit. */
static int binding_scope[256], active[256], scope_depth;


/* Debug owners are unique across sibling blocks, unlike lexical depth. */
static int debug_scopes[65], debug_scope_serial;
static int logic_serial;            /* Logical expression label identities, reset per translation. */
static int blocks_used;             /* Entry plus all terminal/logical CFG blocks, bounded by FIR_BLOCKS. */
static int result_real;             /* Interface return type, checked against the definition before expressions. */
static FirType table_values[1001];  /* Per-SSA types for bounded numeric and table profiles. */
static FirType table_bindings[256]; /* Declared/inferred local types, reset for each translation. */
static FirAbcType abc_local_types[256]; /* Coercion type for each managed binding. */
static int table_cells[256];        /* Per-binding typed cell identities, -1 until loop promotion. */
static int loop_serial;             /* Unique loop labels in the translation. */
static int loop_depth;              /* Active loop count, bounded with parser nesting. */
static int loop_id[65];             /* Active innermost transfer target IDs. */
static int loop_iteration[65];      /* Whether continue must pass through a cursor step. */
static int loop_continues[65];      /* At least one reachable continue edge to the cursor step. */
static int path_closed;             /* Current loop statement path already ends in a transfer. */
static int conditional_serial;      /* Unique structured loop-if labels. */
static int conditional_depth;       /* Active loop-if lexical join contexts. */
static int conditional_scope[65];   /* Outer lexical scope of each structured join. */
static unsigned char loop_initialized[65][256]; /* Entry initialization facts for outer bindings. */
static int loop_entry_cells[65][256];           /* Entry cell IDs; body-only cells cannot escape. */
static int loop_for_context[65];                /* Counted-for step context, -1 for while/snapshot loops. */
static int loop_names[65];                      /* Binding prefix present before each active loop body. */
static int terminal; /* The last emitted arm already terminates and needs no footer return. */


#define SOURCE_SWITCH_NESTING 64 /* Shared source statement nesting bound. */


/* EN: Track one active switch and its strictly local break target.
 * RU: Отслеживать активный switch и его собственную цель break. */
typedef struct
{
    int id;               /* Unique FIR label prefix in the function. */
    int selector;         /* SSA value evaluated before selection. */
    int loop_level;       /* Loop depth when the selection opened. */
    int clauses;          /* Number of admitted labels. */
    int default_clause;   /* Zero-based default label, or -1. */
    int breaks;           /* A reachable break edge targets the exit. */
} SourceSwitch;

static SourceSwitch switches[SOURCE_SWITCH_NESTING]; /* Active selections, outermost first. */
static int switch_depth;  /* Number of current selections. */
static int switch_serial; /* Counter for new selection labels. */


/* Saved incoming/true-arm environments for a structured choice. No runtime
 * owners are held here: IDs name private SSA payloads/cells in staged FIR. */
typedef struct
{
    int names;               /* Binding prefix visible before either arm. */
    int incoming[256];       /* Incoming initialized-value IDs or -1. */
    int incoming_cells[256]; /* Dominating typed cells or -1. */
    int yes[256];            /* True-arm exit value IDs. */
    int yes_cells[256];      /* True-arm exit cell identities. */
} SourceChoiceState;

static SourceChoiceState choices[FIR_BLOCKS / 2]; /* Bounded request-local snapshots, slot zero unused. */


/* One staged classic-for header step. Streams are owned until end/release. */
typedef struct
{
    FILE *step;                  /* Owned temporary FIR step body, NULL when the slot is free. */
    FILE *parent;                /* Borrowed original FIR destination, never closed here. */
    int names;                   /* Header binding prefix; declarations are forbidden in the step. */
    int incoming[256];           /* Source facts before staging; restored before the first body. */
    unsigned char required[256]; /* Uninitialized header reads requiring proof at every step edge. */
    unsigned char ready[256];    /* Intersection of initialization facts at incoming step edges. */
    SourceMark origin[256];      /* First deferred read span for a failing proof, never a runtime pointer. */
} SourceForContext;

static SourceForContext for_contexts[64]; /* Active nested header/body contexts. */
static int for_step_context = -1;         /* Current captured step, -1 in ordinary source code. */

/* EN: Save the completion selected by one protected AS3 arm.
 * RU: Сохранить исход, выбранный одной защищённой ветвью AS3. */
typedef enum
{
    CleanupReturn,   /* Return from the active method. */
    CleanupBreak,    /* Leave the enclosing loop or switch. */
    CleanupContinue, /* Advance the enclosing loop. */
    CleanupThrow,    /* Propagate the original exception. */
    CleanupNormal    /* Resume the statement after the try. */
} CleanupAction;

/* EN: Own the staged try and catch instructions until the following clause is known.
 * RU: Хранить черновые инструкции try и catch до разбора следующего блока. */
typedef struct SourceCleanup
{
    struct SourceCleanup *outer; /* Borrowed next enclosing protected region. */
    FILE *parent;                /* Borrowed FIR stream. */
    FILE *body;                  /* Owned staged instructions until the header is written. */
    int id;                      /* Unique FIR label prefix. */
    int reason;                  /* Private integer completion cell. */
    int value;                   /* Private cell for a return or exception payload. */
    int loop_level;              /* Loops active outside the protected region. */
    int switch_level;            /* Switches active outside the protected region. */
    unsigned actions;            /* Bit mask of admitted completion paths. */
} SourceCleanup;

static SourceCleanup cleanup_scopes[64]; /* Same nesting bound as lexical source blocks. */
static SourceCleanup *cleanup_active;     /* Innermost protected block still being parsed. */
static int cleanup_depth;                /* Includes finally bodies being parsed. */
static int cleanup_serial;               /* Next protected block identifier in this method. */

/* EN: Route an outward transfer through its pending cleanup when required.
 * RU: При необходимости направить выход через ожидающую очистку. */
static int source_cleanup_transfer(CleanupAction action, int value, int switch_break);

/* EN: Close scratch streams left by parser recovery.
 * RU: Закрыть черновые потоки, оставшиеся после восстановления парсера. */
static void source_cleanup_release(void);

/* Emit a typed operation after sticky source errors have been checked. */
static int table_operation(FirType type, const char *spelling, int a, int b);

/* Allocate and record one staged SSA value. */
static int table_value(FirType type);


/* The managed namespace lowering owns the scope snapshots. */
static void source_abc_namespace_enter(int depth);
static void source_abc_namespace_leave(int depth);
static unsigned source_abc_namespace_extent(void);
static void source_abc_namespace_restore(unsigned count);

/* EN: Inspect or shadow a borrowed name in the active task snapshot.
 * RU: Проверить или затенить имя из снимка текущей задачи. */
static void source_task_access(int name);
static int source_task_capture_name(int name);
static void source_task_release(void);

/* EN: Initialize a body on out after its caller has retired or parked the previous body.
 * RU: Инициализировать тело на out после освобождения или сохранения предыдущего тела. */
static void configure_body(FILE *out, int language)
{
    alias_count = 0;
    alias_total = 0;
    alias_scope = 0;
    alias_header[0] = 0;
    alias_target[0] = 0;
    location.line = 0;
    location.offset = -1;
    location.length = 0;
    source_line = 0;
    destination = out;
    profile = language;
    integer_mode = language == 4;
    serial = failed = name_count = scope_depth = debug_scope_serial = 0;
    debug_scopes[0] = 0;
    terminal = logic_serial = 0;
    blocks_used = 1;
    result_real = 0;
    loop_serial = loop_depth = 0;
    switch_serial = switch_depth = 0;
    cleanup_active = NULL;
    cleanup_depth = 0;
    cleanup_serial = 0;
    path_closed = conditional_serial = conditional_depth = 0;
    memset(table_cells, -1, sizeof(table_cells));
    memset(for_contexts, 0, sizeof(for_contexts));
    for_step_context = -1;
    memset(table_values, 0, sizeof(table_values));
    memset(table_bindings, 0, sizeof(table_bindings));
    memset(abc_local_types, 0, sizeof(abc_local_types));
}


/* EN: Release the previous translation and attach the caller's borrowed output stream.
 * RU: Освободить предыдущую трансляцию и подключить заимствованный выходной поток. */
void source_config(FILE *out, int language)
{
    source_release();
    configure_body(out, language);
}


/* Query semantic rejection separately from generated syntax diagnostics. */
int source_failed(void)
{
    return failed;
}


/* Report the first semantic failure without producing a deliverable file. */
static void reject(const char *message)
{
    char text[512];
    snprintf(text, sizeof(text), "source line %d: %s", source_line, message);
    source_error(FIR_DIAG_SEMANTIC, 0, location.offset, location.length, text);
    failed = 1;
}


/* Capture a complete spelling; never silently truncate a long token. */
static void spelling(char *out)
{
    strcpy(out, token);
}


#include "lower_scalar.inc"
#include "lower_bindings.inc"
#include "lower_aliases.inc"
#include "lower_source_flow.inc"
#include "lower_emit.inc"
#include "lower_project.inc"
#include "lower_table_literals.inc"
#include "lower_conditions.inc"
#include "lower_table_values.inc"
#include "lower_table_bindings.inc"
#include "lower_exceptions.inc"
#include "lower_cleanup.inc"
#include "lower_switch.inc"
#include "lower_loops.inc"
#include "lower_branches.inc"
#include "lower_task.inc"
