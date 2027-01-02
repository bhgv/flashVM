/* Copyright (c) 2026 bhgv
 * EN: Private native debug registry and bounded request/result storage.
 * RU: Private native debug registry и bounded request/result storage.
 */
#ifndef DVM_DEBUG_INTERNAL_H
#define DVM_DEBUG_INTERNAL_H
#include "debugger.h"
#include "condition.h"
#include "channel_sync.h"
#include "diagnostics/location.h"
#include "jit_fault/signals.h"
#include "migration/trace.h"
#include "migration/state.h"
#include "migration/grants.h"
#include <pthread.h>
#include <sys/types.h>


/* EN/RU: Stop reasons distinguish an instruction boundary from an audited native call.
 * Причины stop различают instruction boundary и audited native call. */
enum
{
    DebugRunning = 0, /* Last publication only, not frozen memory. */
    DebugPaused = 1,  /* Requested boundary/native continuation is retained. */
    DebugFaulted = 2  /* Original managed throw has not reached handler/unwind. */
};


#define DVM_DEBUG_COMMAND_BYTES 1152 /* Token, full hex module path and a bounded operand plan. */
#define DVM_DEBUG_POINTS 16 /* Number of exact module coordinates held by one resident. */

typedef struct DebugPoint
{
    char path[DVM_DIAG_PATH_BYTES]; /* Exact module path from the command or the resident's publication. */
    int pc; /* Original Dis instruction index, independent of native code addresses. */
    DebugCondition condition; /* Compiled numeric comparisons, empty for an ordinary point. */
} DebugPoint;


/* [GC:] EN: No owned managed reference. Frozen publication is borrowable ONLY
 * while wake is held AND native_ready is set; gate blocks source reentry.
 * RU: Нет owned managed references. Frozen publication заимствуется ТОЛЬКО под
 * wake при native_ready; gate запрещает source reentry. */
typedef struct DebugTarget
{
    struct DebugTarget *next;        /* Registry owns native card until owner withdraws. */
    FVM_PortSync *wake;              /* Protect every field except immutable pid/next. */
    unsigned long steps;             /* Saturating admitted-op count, debug mode only. */
    int pid;                         /* VM-lifetime PID, not a cross-VM capability. */
    int migration_job;               /* Immutable root PID of this launch. */
    char local_key[33];              /* Private local run capability, empty for an ordinary resident. */
    int entry_pending;              /* Local launch still owes its first authored stop. */
    int requested;                   /* Cooperative pause request, never pthread suspension. */
    int migration_requested;          /* Advance transient waits to an instruction boundary for capture. */
    int migration_sealed;             /* Remote publication may be in flight, forbidding local resume. */
    struct DVM_Cancel *migration_interrupt; /* Borrowed opt-in native wait, protected by wake. */
    int migration_interrupted;        /* This specific wait was stopped for migration. */
    int terminate;                   /* Source owner applies managed termination. */
    int closing;                     /* Runtime shutdown releases every native gate. */
    int native_ready;                /* Matching source NATIVE publication is stable. */
    int state;                       /* DebugRunning/Paused/Faulted. */
    int boundary;                    /* Current owner is before an instruction, permitting single-step. */
    int interpreter_only;            /* Atomic owner policy, set only at a retained Dis boundary. */
    int last_engine;                 /* Committed engine of the previous opcode, under wake. */
    int step_after;                  /* Pause on the next original Dis instruction boundary. */
    const uchar *step_over;          /* Compared on the active owner, never read by the debugger. */
    int step_out;                    /* Also skip the frame itself until it returns. */
    const uchar *step_frame;         /* Origin frame for a bounded PC step. */
    const Modlink *step_module;       /* Owner-bound identity, compared only inside the origin frame. */
    int step_pc;                     /* Last forward PC inside the same source interval. */
    int step_end;                    /* Exclusive interval end, or zero for a raw step. */
    unsigned point_count;           /* Active prefix of the exact breakpoint table. */
    DebugPoint points[DVM_DEBUG_POINTS]; /* Modified under wake, referenced only at owner checkpoints. */
    int refused;                     /* Original fault could not be parked safely. */
    int fault;                       /* Original throw still precedes exception handler. */
    int guard_error;                 /* Required condition operand could not be sampled. */
    Prog *process;                   /* Borrowed only while native_ready and wake held. */
    DVM_JitFault native_fault;       /* Copied CPU signal context, never used to resume execution. */
    REG registers;                   /* Diagnostic publication, never resume source. */
    Inst *migration_pc;              /* Exact last admitted Dis instruction on this owner. */
    uint64_t migration_wait_order;   /* Registration order of the withdrawn wait at this stop. */
    const void *migration_return_frame; /* Checked builtin frame issuing a result. */
    void *migration_return_slot; /* Borrowed destination until successful native return. */
    size_t migration_return_size; /* Validated complete result span. */
    MigrationTrace migration; /* Owner-local provenance, frozen with registers. */
    unsigned char *migration_state; /* Immutable bytes for the current stop. */
    size_t migration_length; /* Length of immutable snapshot data. */
    MigrationMember *migration_members; /* Native-only source fence identities. */
    size_t migration_member_count; /* Number of source owners to retire together. */
    MigrationGrants migration_grants; /* Existing capability roots retained by this stop. */
    Inst instruction;                /* Exact last admitted Dis opcode/operands. */
    DVM_DiagnosticLocation location; /* Copied immutable module display/PC. */
    char error[128];                 /* Bounded copied original error; not a heap string. */
} DebugTarget;


/* EN/RU: Process-wide supervisor lifetime; registry lock precedes target wake.
 * Lifetime supervisor процесса; registry lock предшествует target wake. */
int dvm_debug_reload_slot(void);
int dvm_debug_reload_initial_stop(int pid);
int dvm_debug_reload_admit(const DebugTarget *target, unsigned long steps, uint32_t fingerprint, int memory);

typedef struct DebugService
{
    FVM_PortSync *lock;        /* Protect native target links through destruction. */
    DebugTarget *targets;      /* Live VM targets, excluding GC/I/O/debug helper. */
    pthread_t thread;          /* Independent native-only control transport thread. */
    int input;                 /* Owned pipe input, or -1 for socket transport. */
    int output;                /* Owned pipe output, separate from guest stdout. */
    int events;                /* Owned change-notice socket, or zero when absent. */
    int listener;              /* Owned local socket; no ordinary guest FD use. */
    FVM_PortSync *reload_wake;  /* Independent revision latch for native reload completion. */
    unsigned long reload_revision; /* Reload wait cursor, protected by reload_wake. */
    int stop_fd;               /* Owned native wake FD; zero when no transport. */
    int stopping;              /* Atomic stop predicate paired with stop_fd. */
    unsigned long made;        /* Native cards allocated, atomic debug-only accounting. */
    unsigned long freed;       /* Native cards withdrawn/destroyed, atomic. */
    unsigned long unhandled;   /* Continued unhandled errors affect final application status. */
    unsigned long faults;      /* Managed first-chance fault events, atomic. */
    unsigned long inspections; /* Read-only frozen inspection attempts, atomic. */
    int started;               /* pthread lifetime has begun. */
    dev_t device;              /* Socket pathname identity before unlink. */
    ino_t inode;               /* Refuse cleanup of a replacement pathname. */
    char session[33];          /* Random VM session identity prevents stale PID commands on reattach. */
    char path[108];            /* Owned bounded sockaddr_un pathname. */
} DebugService;

extern DebugService dvm_debug_service; /* Initialized before VM owners; freed after join. */


/* EN: Wake the subscriber to reread the registry. Never wait for the subscriber.
 * RU: Разбудить подписчика для чтения реестра. Не ждать подписчика. */
void dvm_debug_notice(void);

/* EN: Notify external observers and this exact local scope.
 * RU: Уведомить внешних получателей и данную локальную область. */
void dvm_debug_notice_key(const char *key);

/* EN: Allocate/retire the private transport shutdown event before/after its thread.
 * RU: Создать/удалить событие остановки транспорта до запуска/после join. */
int dvm_debug_transport_open_wake(void);

/* EN: Publish native lifecycle progress without acquiring target or registry locks.
 * RU: Опубликовать изменение жизненного цикла без захвата замков целей или реестра. */
void dvm_debug_reload_notice(void);
void dvm_debug_transport_close_wake(void);

/* EN: Block for input on fd (negative: only shutdown), return one if ready,
 * zero on stop or a poll error; no periodic deadlines.
 * RU: Ждать вход fd (отрицательный: только остановку), один при готовности,
 * ноль при остановке/ошибке; без периодических сроков. */
int dvm_debug_transport_wait(int fd);



/* EN: Copy catalog headers or a revision-checked byte page into native reply storage.
 * RU: Скопировать заголовки каталога или страницу байтов указанной версии в буфер ответа. */
void dvm_debug_catalog(const char *key, int index, const char *suffix, int bytes, char *output, size_t capacity);
unsigned long dvm_debug_catalog_version(void);
void dvm_debug_catalog_clear(void);


/* EN: Replace the old root's row in place, preserving other jobs and module registrations.
 * RU: Заменить строку корня на месте, сохранив записи других задач и модулей. */
void dvm_debug_catalog_replace(const char *previous, const Module *module, unsigned char **symbols, size_t size);


/* EN: Clear the admitted step rule on this resident under its wake lock.
 * RU: Снять правило шага резидента под его блокировкой wake. */
void dvm_debug_clear_step(DebugTarget *target);


/* EN/RU: Serve bounded one-line native commands; no guest callback or arbitrary pointers.
 * Обслужить bounded native command; без guest callback либо arbitrary pointers. */
void dvm_debug_command(const char *line, char *output, size_t capacity);


/* EN: Write copied process statistics and timings to the borrowed JSON buffer.
 * RU: Записать скопированную статистику и замеры в заимствованный буфер JSON. */
void dvm_debug_profile(char *output, size_t capacity);


/* EN/RU: Generate one native session identity before accepting control commands.
 * Создать native session identity до приёма control commands. */
int dvm_debug_session_init(void);


/* [GC:] EN/RU: Inspector lazily attaches its own GC owner; detach before GC shutdown.
 * Inspector лениво подключает собственного GC owner; отключить до GC shutdown. */
int dvm_debug_inspector_enter(void);
void dvm_debug_inspector_leave(void);
void dvm_debug_inspector_stop(void);


/* [GC:] EN: Inspect frozen target under wake/native gate, using this helper's ACTIVE
 * admission and ordinary shared range guards. Output is native bounded text only.
 * RU: Исследовать frozen target под wake/native gate, с ACTIVE admission helper
 * и обычными shared range guards. Output — только bounded native text. */
void dvm_debug_inspect(DebugTarget *target, const char *command, char *output, size_t capacity);


/* EN/RU: Observe native namespace of retained target under caller-held wake gate.
 * Читать native namespace retained target под wake gate caller; bounded JSON.
 * No GC admission or host I/O / Без GC admission и host I/O. */
void dvm_debug_namespace(DebugTarget *target, const char *line, char *output, size_t capacity);


/* EN/RU: Run local transport; never execute a Prog or become its register owner.
 * Обслуживать local transport; не исполнять Prog и не становиться owner его REG. */
void *dvm_debug_transport(void *argument);


/* EN/RU: Serve explicit inherited pipes; debugger disconnect never resumes guests.
 * Обслуживать explicit inherited pipes; disconnect не возобновляет guests. */
void dvm_debug_pipe_loop(void);
#endif
