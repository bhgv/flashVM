/* Copyright (c) 2026 bhgv
 * EN: Copy script reports to a cancellable, scope-bound diagnostic receiver.
 * RU: Передача копий ошибок скрипта отменяемому получателю своей области.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "raise.h"
#include "limboscriptmod.h"
#include "sys_capture.h"
#include "script.h"
#include "script_symbols.h"
#include <stdio.h>
#include "shared_bytes.h"
#include "runqueue.h"
#include "runtime_gc.h"
#include "vfs/cancel.h"
#include "vfs/native_wait.h"
#include "debugger/migration_source.h"
#include <pthread.h>

#define SYMBOL_FILE_LIMIT (4U * 1024U * 1024U) /* Includes .sbl tail, not the executable image. */
#define SCRIPT_INBOX 16U /* Maximum queued reports across live desktop scopes. */

/* EN: Own one queued report. / RU: Один отчёт в очереди. */
typedef struct ScriptMessage
{
    int scope;              /* Process identity established before spawning. */
    DvmScriptError report;  /* Owned, pointer-free copy. */
} ScriptMessage;

/* EN: Generated result layout. / RU: Раскладка результата генератора. */
typedef struct ScriptResult
{
    String *path;           /* [GC:] Owned logical source path. */
    WORD line;              /* One-based line or zero. */
    WORD offset;            /* UTF-8 byte offset or -1. */
    WORD length;            /* UTF-8 byte length at offset. */
    WORD column;            /* Zero-based runtime column or -1. */
    WORD end_column;        /* Exclusive runtime column or -1. */
    String *note;           /* [GC:] Owned error text. */
    String *trace;          /* [GC:] Owned text of the traceback. */
    WORD kind;              /* Native event classification. */
} ScriptResult;

static pthread_mutex_t reports_lock = PTHREAD_MUTEX_INITIALIZER; /* Serializes only copies and wait admission. */
static pthread_cond_t reports_ready = PTHREAD_COND_INITIALIZER;   /* Report arrival or cancellation. */
static ScriptMessage inbox[SCRIPT_INBOX];                        /* No managed data in native waits. */
static size_t reports_count;                                     /* Occupied prefix of inbox. */


/* EN: Read one's inherited diagnostic scope. / RU: Прочитать свою область диагностики. */
static int current_scope(void)
{
    Prog *process = currun();
    return process ? ((DVM_RuntimeProcess *)process)->script_scope : 0;
}


/* EN: Copy report into the inherited desktop queue. Shell requests are
 * acknowledged only when admitted. New diagnostics may replace older diagnostics.
 * RU: Скопировать отчёт в унаследованную очередь. Запрос shell подтверждается
 * после приёма. Новая диагностика может вытеснить старую диагностику. */
static int queue_report(const DvmScriptError *report)
{
    int scope = current_scope();
    if (!scope)
    {
        return 0;
    }
    pthread_mutex_lock(&reports_lock);
    if (reports_count == SCRIPT_INBOX)
    {
        size_t index = 0;
        if (report->kind == DVM_SCRIPT_DIAGNOSTIC)
        {
            while (index < reports_count && inbox[index].report.kind != DVM_SCRIPT_DIAGNOSTIC)
            {
                ++index;
            }
        }
        if (report->kind != DVM_SCRIPT_DIAGNOSTIC || index == reports_count)
        {
            pthread_mutex_unlock(&reports_lock);
            return 0;
        }
        --reports_count;
        memmove(inbox + index, inbox + index + 1, (reports_count - index) * sizeof(*inbox));
    }
    inbox[reports_count++] = (ScriptMessage){scope, *report};
    pthread_cond_broadcast(&reports_ready);
    pthread_mutex_unlock(&reports_lock);
    return 1;
}


/* EN/RU: See script.h. / См. script.h. */
void dvm_script_publish(const DvmScriptError *report)
{
    queue_report(report);
}


/* EN: Wake native waits from the cancellation tap. No guest state is borrowed.
 * RU: Разбудить ожидания при отмене. Состояние гостя не заимствуется. */
static void wake_receiver(void *unused)
{
    (void)unused;
    pthread_mutex_lock(&reports_lock);
    pthread_cond_broadcast(&reports_ready);
    pthread_mutex_unlock(&reports_lock);
}


/* EN: Wait outside the heap for a copied report in scope. Return zero when
 * the caller is cancelled. Only this resident waits and owns report.
 * RU: Ждать вне кучи копию отчёта области scope. Вернуть ноль при отмене.
 * Ждёт только текущая задача, report принадлежит ей. */
static int wait_report(int scope, DvmScriptError *report)
{
    size_t index = 0;
    DVM_Cancel *cancel = dvm_cancel_current();
    DVM_CancelTap *tap = dvm_cancel_subscribe(cancel, wake_receiver, NULL, NULL);
    if (!tap)
    {
        return 0;
    }
    int found = 0;
    pthread_mutex_lock(&reports_lock);
    while (!dvm_cancel_requested(cancel))
    {
        for (index = 0; index < reports_count && inbox[index].scope != scope; ++index)
        {
        }
        if (index < reports_count)
        {
            *report = inbox[index].report;
            --reports_count;
            memmove(inbox + index, inbox + index + 1, (reports_count - index) * sizeof(*inbox));
            found = 1;
            break;
        }
        pthread_cond_wait(&reports_ready, &reports_lock);
    }
    pthread_mutex_unlock(&reports_lock);
    dvm_cancel_unsubscribe(tap);
    return found;
}


/* [GC:] EN: Clear only the exact mapped roots, then publish native scalar
 * defaults. result is rooted writable packed VM storage.
 * RU: Очистить ровно корни кортежа и записать значения по умолчанию.
 * result — закреплённая доступная для записи память VM. */
static void empty_result(void *result)
{
    uchar *slot = result;
    void *owners[] = {
        dvm_sys_owner(slot + offsetof(ScriptResult, path)),
        dvm_sys_owner(slot + offsetof(ScriptResult, note)),
        dvm_sys_owner(slot + offsetof(ScriptResult, trace)),
    };
    dvm_sys_owners(owners, sizeof(owners) / sizeof(owners[0]));
    ScriptResult empty = {H, 0, -1, 0, -1, -1, H, H, DVM_SCRIPT_DIAGNOSTIC};
    memcpy(slot, &empty, sizeof(empty));
    for (size_t index = 0; index < sizeof(owners) / sizeof(owners[0]); ++index)
    {
        destroy(owners[index]);
    }
}


/* [GC:] EN: Establish a fresh inherited scope on this process only.
 * frame is the native call; return one while an ACTIVE process exists.
 * RU: Назначить область только текущей задаче с наследованием при spawn.
 * frame — нативный вызов; вернуть один при наличии активной задачи. */
void Limboscript_listen(void *frame)
{
    F_Limboscript_listen call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_listen, ret), sizeof(*call.ret));
    Prog *process = currun();
    WORD result = process != NULL;
    if (process)
    {
        ((DVM_RuntimeProcess *)process)->script_scope = process->pid;
    }
    memmove(call.ret, &result, sizeof(result));
}


/* [GC:] EN: Block only the calling resident for the next native copy. Write
 * the copied strings into mapped VM roots after reentry. Cancellation leaves
 * an empty result. frame and its return slot stay rooted throughout.
 * RU: Ждать следующую копию только в вызывающей задаче. После возвращения
 * записать строки в корни VM. При отмене вернуть пустой результат. */
void Limboscript_recv(void *frame)
{
    F_Limboscript_recv call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_recv, ret), sizeof(ScriptResult));
    empty_result(call.ret);
    int scope = current_scope();
    if (!scope)
    {
        return;
    }
    DVM_VfsWait *wait = NULL;
    int released = dvm_vfs_path_enter(&wait);
    if (released < 0)
    {
        return;
    }
    DvmScriptError report;
    DVM_Cancel *cancel = dvm_cancel_current();
    dvm_debug_migration_interruptible(cancel);
    int found = wait_report(scope, &report) && report.path[0];
    int interrupted = dvm_debug_migration_interrupted(cancel);
    int cancelled = dvm_vfs_wait_end(wait);
    dvm_runtime_gc_native_enter(released);
    if (found && (!cancelled || interrupted))
    {
        uchar *slot = (uchar *)call.ret;
        ScriptResult result = {H, report.line, report.offset, report.length, report.column,
            report.end_column, H, H, report.kind};
        memcpy(slot, &result, sizeof(result));
        retstr(report.path, slot + offsetof(ScriptResult, path));
        retstr(report.note, slot + offsetof(ScriptResult, note));
        retstr(report.trace, slot + offsetof(ScriptResult, trace));
    }
    else if (interrupted)
    {
        WORD kind = DVM_SCRIPT_TRANSFER;
        memcpy((uchar *)call.ret + offsetof(ScriptResult, kind), &kind, sizeof(kind));
    }
}


/* [GC:] EN: Copy the shell's rooted canonical path into the inherited queue.
 * Return one only after admission. The receiver opens the actual Dis file.
 * RU: Скопировать закреплённый путь shell в унаследованную очередь.
 * Вернуть один после приёма. Файл Dis открывает получатель. */
void Limboscript_edit(void *frame)
{
    F_Limboscript_edit call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_edit, ret), sizeof(*call.ret));
    WORD accepted = 0;
    if (call.path != H && call.path)
    {
        const char *path = string2c(call.path);
        DvmScriptError report = {0};
        size_t bytes = strlen(path);
        if (path[0] == '/' && bytes < sizeof(report.path))
        {
            memcpy(report.path, path, bytes + 1);
            report.kind = DVM_SCRIPT_EDIT;
            report.offset = report.column = report.end_column = -1;
            accepted = queue_report(&report);
        }
    }
    memmove(call.ret, &accepted, sizeof(accepted));
}


/* EN: Select the copied metadata to render after parsing one symbol map.
 * RU: Выбрать копируемые метаданные после разбора одной карты символов. */
typedef enum SymbolProjection
{
    SymbolPosition, /* Original source coordinates or inverse line lookup. */
    SymbolSpan,     /* Instruction range at a source location. */
    SymbolSources,  /* Copied module name, instruction count and source files. */
    SymbolSlots     /* Copied typed frame declarations for debugger conditions. */
} SymbolProjection;


/* EN: Render only the selected static source-map projection from native storage.
 * RU: Скопировать из нативной карты только запрошенную часть статических метаданных. */
static void render_symbols(const SblMap *map, const char *name, int pc, int instructions,
                           SymbolProjection projection, char output[DVM_SCRIPT_SYMBOL_VIEW])
{
    if (projection == SymbolSources)
    {
        const char *module = sblmap_module(map);
        size_t count = sblmap_count(map);
        if (module && count && count <= INT32_MAX &&
            ((!name[0] && instructions == 0) || (!strcmp(module, name) && count == (size_t)instructions)))
        {
            char hex[129];
            dvm_script_symbol_hex(hex, sizeof(hex), module);
            if (hex[0] != '-')
            {
                size_t used = (size_t)snprintf(output, DVM_SCRIPT_SYMBOL_VIEW, "%s %zu;", hex, count);
                dvm_script_symbol_files(map, output + used, DVM_SCRIPT_SYMBOL_VIEW - used);
            }
        }
    }
    else if (projection == SymbolSpan)
    {
        dvm_script_symbols_span(map, name, pc, instructions, output);
    }
    else if (projection == SymbolSlots)
    {
        dvm_script_symbol_slots(map, name, pc, instructions, output);
    }
    else if (pc < 0)
    {
        dvm_script_symbols_line(map, name, -pc, instructions, output);
    }
    else
    {
        dvm_script_symbols_view(map, name, pc, instructions, output);
    }
}


/* [GC:] EN: Snapshot inputs before leaving the caller heap. The parser needs
 * neither the target process nor its namespace. Publish only copied text.
 * RU: Скопировать аргументы перед выходом из кучи. Разбору не нужны
 * отлаживаемая задача и её пространство имён. Вернуть копию текста. */
static void project_symbols(Array *source, String *label, WORD pc, WORD instructions,
                            String **result, SymbolProjection projection)
{
    dvm_sys_owner(&label);
    dvm_sys_owner(&source);
    dvm_sys_owner(result);
    if ((label != H && D2H(label)->t != &Tstring) ||
        (source != H && (D2H(source)->t != &Tarray || source->t == nil ||
            source->t == H || source->t->size != 1 || source->t->np != 0)))
    {
        error(exType);
    }
    char output[DVM_SCRIPT_SYMBOL_VIEW] = "";
    int files = projection == SymbolSources;
    if (source != H && source->len > 0 && (unsigned)source->len <= SYMBOL_FILE_LIMIT &&
        instructions <= INT32_MAX && ((files && instructions >= 0) ||
        (label != H && instructions > 0 && pc >= (projection == SymbolPosition ? -INT32_MAX : 0) && pc < instructions)))
    {
        char name[64];
        const char *text = label == H ? "" : string2c(label);
        size_t size = source->len;
        unsigned char *data = strlen(text) < sizeof(name) ? malloc(size) : NULL;
        if (data)
        {
            strcpy(name, text);
            if (!dvm_runtime_bytes_snapshot(source->data, data, size))
            {
                int released = dvm_runtime_gc_native_try_leave();
                if (released >= 0)
                {
                    SblMap *map = dvm_script_symbols_parse(data, size, NULL, 0);
                    render_symbols(map, name, (int)pc, (int)instructions, projection, output);
                    sblmap_destroy(map);
                    dvm_runtime_gc_native_enter(released);
                }
            }
            free(data);
        }
    }
    retstr(output[0] ? output : nil, result);
}


/* EN: Dispatch the location or inverse-line projection from the generated Limbo frame.
 * RU: Передать позицию или поиск по строке из сгенерированного кадра Limbo. */
void Limboscript_symbols(void *frame)
{
    F_Limboscript_symbols call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_symbols, ret), sizeof(*call.ret));
    project_symbols(call.data, call.name, call.pc, call.instructions, call.ret, SymbolPosition);
}


/* EN: Dispatch the interval projection using the identical Limbo signature.
 * RU: Передать запрос диапазона с той же сигнатурой Limbo. */
void Limboscript_span(void *frame)
{
    F_Limboscript_span call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_span, ret), sizeof(*call.ret));
    project_symbols(call.data, call.name, call.pc, call.instructions, call.ret, SymbolSpan);
}


/* EN: Dispatch the bounded source catalog projection without reading a guest module.
 * RU: Передать запрос ограниченного каталога без чтения модуля гостя. */
void Limboscript_sources(void *frame)
{
    F_Limboscript_sources call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_sources, ret), sizeof(*call.ret));
    project_symbols(call.data, call.name, 0, call.instructions, call.ret, SymbolSources);
}


/* EN: Project typed frame declarations from the declared .sbl data for one original Dis PC.
 * RU: Скопировать типизированные объявления кадра из .sbl для одного исходного PC Dis. */
void Limboscript_slots(void *frame)
{
    F_Limboscript_slots call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_slots, ret), sizeof(*call.ret));
    project_symbols(call.data, call.name, call.pc, call.instructions, call.ret, SymbolSlots);
}


/* EN/RU: See script.h. / См. script.h. */
void dvm_script_initialize(void)
{
    F_Limboscript_recv layout;
    if (sizeof(*layout.ret) != sizeof(ScriptResult) ||
        builtinmod("$Limboscript", Limboscriptmodtab, Limboscriptmodlen) == nil)
    {
        error("Limbo script diagnostic module registration failed");
    }
}
