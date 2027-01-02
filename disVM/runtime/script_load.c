/* Copyright (c) 2026 bhgv
 * EN: Read .bs through the current namespace and load the compiled image in memory.
 * RU: Чтение .bs через текущее пространство имён и загрузка образа из памяти.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "kernel.h"
#include "script.h"
#include "script_symbols.h"
#include "runtime_gc.h"
#include "debugger/debugger.h"
#include "sblmap.h"
#include "vfs/guest.h"
#include "vfs/native_wait.h"
#include "vfs/cancel.h"
#include "vfs/launch/runtime.h"
#include "runt.h"
#include "launch_files.h"
#include "shared_bytes.h"
#include "sys_capture.h"
#include <stdio.h>
#include <limits.h>

/* EN: Report the compiler's location in the caller's workspace. Copy native
 * result data before disposing the job. The shell reads the usual %r.
 * RU: Передать координаты компилятора в область вызывающей задачи. Копировать
 * результат до освобождения задания. Оболочка читает обычный %r. */
static void compile_failure(const char *path, const DvmCompileOutput *output)
{
    DvmScriptError report = {0};
    report.line = output->line;
    report.offset = output->offset;
    report.length = output->length;
    report.column = -1;
    report.end_column = -1;
    const char *file = output->file[0] ? output->file : path;
    snprintf(report.path, sizeof(report.path), "%s", file);
    snprintf(report.note, sizeof(report.note), "%s", output->note[0] ? output->note : output->message);
    dvm_script_publish(&report);
    kwerrstr("%s", output->message);
}


/* EN/RU: See script.h. / См. script.h. */
Module *dvm_script_load(char *path)
{
    DVM_Namespace *active = dvm_namespace_current_group();
    DVM_Namespace *group = active ? dvm_namespace_copy(active) : NULL;
    DVM_NamespacePlan plan;
    if (!group || !dvm_namespace_plan(group, path, &plan))
    {
        dvm_namespace_release(group);
        kwerrstr("invalid Limbo script path");
        return NULL;
    }

    DVM_VfsWait *wait = NULL;
    int released = dvm_vfs_path_enter(&wait);
    if (released < 0)
    {
        dvm_namespace_release(group);
        kwerrstr("cannot start Limbo script compilation");
        return NULL;
    }
    unsigned char *source = NULL;
    size_t size = 0;
    int opened = dvm_limbo_source(group, plan.path, 0, &source, &size);
    DvmCompileOutput output = {0};
    SblMap *symbols = NULL;
    char symbol_error[192] = "";
    if (opened == 1)
    {
        dvm_compile_limbo(group, plan.path, source, size, 0, NULL, &output);
        if (output.stage == DVM_COMPILE_OK)
        {
            symbols = dvm_script_symbols_parse(output.debug, output.debug_size, symbol_error, sizeof(symbol_error));
        }
    }
    free(source);
    int cancelled = dvm_vfs_wait_end(wait);
    dvm_namespace_release(group);
    dvm_runtime_gc_native_enter(released);

    Module *module = NULL;
    if (cancelled)
    {
        kwerrstr("Limbo script compilation cancelled");
    }
    else if (!opened)
    {
        kwerrstr("Limbo script does not exist");
    }
    else if (opened < 0)
    {
        kwerrstr("cannot read Limbo script %s", plan.path);
    }
    else if (output.stage != DVM_COMPILE_OK)
    {
        compile_failure(plan.path, &output);
    }
    else if (!symbols)
    {
        kwerrstr("cannot read Limbo script source map: %s", symbol_error);
    }
    else
    {
        Dir metadata = {0};
        module = parsemod(plan.path, output.artifact, output.artifact_size, &metadata);
        if (module && (!(module->rt & DONTCOMPILE) || module->compiled || module->jit || module->cstep ||
                       sblmap_count(symbols) != (size_t)module->nprog))
        {
            unload(module);
            module = NULL;
            kwerrstr("invalid Limbo script image or source map");
        }
        if (module)
        {
            module->script_symbols = symbols;
            symbols = NULL;
            dvm_debug_loaded_module(module, &output.debug, output.debug_size);
        }
    }
    dvm_script_symbols_free(symbols);
    free(output.artifact);
    free(output.debug);
    return module;
}


/* EN: Own the immutable launch bytes and module until the caller disposes them.
 * RU: Владеть неизменяемыми байтами и модулем до освобождения вызывающей задачей. */
typedef struct DraftLaunch
{
    unsigned char *image; /* Copied compiler output, borrowed by parsemod. */
    size_t size;          /* Exact byte length. */
    Module *module;       /* The caller's module reference. */
    DVM_LaunchFiles *files; /* Borrowed standard streams for the child, if supplied. */
    int pid; /* Published process identity, copied before dispatch. */
    const char *path; /* Diagnostic module path, copied by the loader. */
    const char *debug_key; /* Optional private debugger grant. */
    unsigned char *symbols; /* Native copied map, transferred to the debugger catalog. */
    size_t symbols_size; /* Exact symbol byte count. */
} DraftLaunch;


/* [GC:] EN: Parse one private image and register a child through the normal hosted launcher.
 * RU: Разобрать частный образ и зарегистрировать потомка штатным механизмом запуска. */
static int launch_draft(void *state)
{
    DraftLaunch *draft = state;
    Dir metadata = {0};
    DVM_LaunchCompletion completion = {
        .files = draft->files,
        .pid = &draft->pid,
        .debug_key = draft->debug_key,
        .workspace_imports = 1
    };
    draft->module = parsemod((char *)draft->path, draft->image, draft->size, &metadata);
    if (!draft->module)
    {
        return 0;
    }
    if (draft->debug_key)
    {
        SblMap *map = dvm_script_symbols_parse(draft->symbols, draft->symbols_size, NULL, 0);
        if (!map || strcmp(sblmap_module(map), draft->module->name) ||
            sblmap_count(map) != (size_t)draft->module->nprog)
        {
            dvm_script_symbols_free(map);
            return 0;
        }
        draft->module->script_symbols = map;
        dvm_debug_local_module(draft->debug_key, draft->module, &draft->symbols, draft->symbols_size);
    }
    return dvm_runtime_launch_child(draft->module, NULL, &completion) != NULL;
}


/* [GC:] EN: Launch from a rooted image and optional borrowed streams. Return the PID
 * or zero. Release the temporary snapshot before returning to the calling guest.
 * RU: Запустить укоренённый образ с необязательными заимствованными потоками.
 * Вернуть PID или ноль. Освободить временный снимок до возврата в guest. */
static int run_image(Array *image, DraftLaunch *draft)
{
    if (image != H && D2H(image)->t == &Tarray && image->t && image->t != H &&
        image->t->size == 1 && image->t->np == 0 && image->len > 0 && image->len <= 2 * 1024 * 1024)
    {
        draft->size = image->len;
        draft->image = malloc(draft->size);
        if (draft->image && !dvm_runtime_bytes_snapshot(image->data, draft->image, draft->size))
        {
            if (!kprotect(launch_draft, draft))
            {
                draft->pid = 0;
            }
            if (draft->module)
            {
                unload(draft->module);
            }
        }
        free(draft->image);
    }
    return draft->pid;
}


/* [GC:] EN: Launch with inherited I/O and publish the legacy zero/one result.
 * RU: Запустить с унаследованным I/O и вернуть прежний результат ноль/один. */
void Limboscript_run(void *frame)
{
    F_Limboscript_run call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_run, ret), sizeof(*call.ret));
    dvm_sys_owner(&call.image);
    DraftLaunch draft = {.path = "/.ide-buffer.dis"};
    WORD started = run_image(call.image, &draft) != 0;
    dvm_sys_scalar_result(&started, call.ret, sizeof(started));
}


/* EN: Pin the three caller-visible numbers as a private descriptor table.
 * RU: Удержать три видимых вызывающему номера в отдельной таблице. */
static DVM_LaunchFiles *capture_streams(WORD input, WORD output, WORD errors)
{
    if (input < 0 || input >= DVM_LAUNCH_FD_COUNT || output < 0 ||
        output >= DVM_LAUNCH_FD_COUNT || errors < 0 || errors >= DVM_LAUNCH_FD_COUNT)
    {
        return NULL;
    }
    int streams[] = {(int)input, (int)output, (int)errors};
    return dvm_launch_files_stdio(streams);
}


/* [GC:] EN: Launch with private standard streams and publish the admitted PID.
 * RU: Запустить с отдельными стандартными потоками и вернуть принятый PID. */
void Limboscript_runstdio(void *frame)
{
    F_Limboscript_runstdio call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_runstdio, ret), sizeof(*call.ret));
    dvm_sys_owner(&call.image);
    DraftLaunch draft = {.path = "/.ide-buffer.dis", .files = capture_streams(call.input, call.output, call.errors)};
    WORD pid = draft.files ? run_image(call.image, &draft) : 0;
    dvm_launch_files_release(draft.files);
    dvm_sys_scalar_result(&pid, call.ret, sizeof(pid));
}


/* [GC:] EN: Copy the source map and start one entry paused in a new debug scope.
 * The native key is returned to its caller, and the diagnostic path uses a
 * separate random label visible to the target.
 * RU: Скопировать карту и запустить точку входа с паузой в новом сеансе.
 * Ключ вернуть вызывающему. У видимого цели имени другой случайный идентификатор. */
void Limboscript_rundebug(void *frame)
{
    F_Limboscript_rundebug call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_rundebug, ret), sizeof(*call.ret));
    dvm_sys_owner(&call.image);
    Array *symbols = dvm_sys_owner(&call.symbols);
    dvm_sys_owner(call.ret);
    char key[33];
    char label[33];
    char path[64];
    char result[64] = "";
    if (symbols != H && D2H(symbols)->t == &Tarray && symbols->t && symbols->t != H &&
        symbols->t->size == 1 && symbols->t->np == 0 && symbols->len > 0 && symbols->len <= 2 * 1024 * 1024 &&
        dvm_debug_local_key(key) && dvm_debug_local_key(label) && dvm_debug_local_events_open(key))
    {
        snprintf(path, sizeof(path), "/.ide-%s.dis", label);
        DraftLaunch draft = {.path = path, .debug_key = key, .symbols_size = symbols->len};
        draft.symbols = malloc(draft.symbols_size);
        if (draft.symbols && !dvm_runtime_bytes_snapshot(symbols->data, draft.symbols, draft.symbols_size))
        {
            draft.files = capture_streams(call.input, call.output, call.errors);
            if (draft.files && run_image(call.image, &draft))
            {
                snprintf(result, sizeof(result), "%d %s", draft.pid, key);
            }
            else
            {
                dvm_debug_local_module_drop(key);
            }
            dvm_launch_files_release(draft.files);
        }
        free(draft.symbols);
        if (!result[0])
        {
            dvm_debug_local_events_close(key);
        }
    }
    retstr(result[0] ? result : nil, call.ret);
}


/* [GC:] EN: Dispatch a local capability-scoped command and publish copied JSON.
 * RU: Выполнить локальную команду сеанса по его ключу и вернуть копию JSON. */
void Limboscript_debugcmd(void *frame)
{
    F_Limboscript_debugcmd call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_debugcmd, ret), sizeof(*call.ret));
    String *key = dvm_sys_owner(&call.key);
    String *command = dvm_sys_owner(&call.command);
    dvm_sys_owner(call.ret);
    char output[4096] = "";
    if (key != H && D2H(key)->t == &Tstring && key->len == 32 &&
        command != H && D2H(command)->t == &Tstring && command->len > 0 && command->len < 1152)
    {
        char grant[33];
        memcpy(grant, string2c(key), sizeof(grant));
        if (strspn(grant, "0123456789abcdef") == sizeof(grant) - 1)
        {
            dvm_debug_local_command(grant, string2c(command), output, sizeof(output));
        }
    }
    retstr(output[0] ? output : nil, call.ret);
}


/* [GC:] EN: Copy key and scalar arguments before leaving the heap, then wait
 * in this resident's cancellable native scope. Publish only a scalar on reentry.
 * RU: Копировать key и скаляры до выхода из кучи; ждать в отменяемой native
 * области этой задачи. После возвращения публиковать только скаляр. */
void Limboscript_debugrecv(void *frame)
{
    F_Limboscript_debugrecv call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_debugrecv, ret), sizeof(*call.ret));
    String *key = dvm_sys_owner(&call.key);
    LONG result = 0;
    if (key != H && D2H(key)->t == &Tstring && key->len == 32 &&
        call.after >= 0 && call.timeout >= -1 && call.timeout <= INT_MAX)
    {
        char grant[33];
        memcpy(grant, string2c(key), sizeof(grant));
        if (strspn(grant, "0123456789abcdef") == sizeof(grant) - 1)
        {
            DVM_VfsWait *wait = NULL;
            int released = dvm_vfs_path_enter(&wait);
            if (released >= 0)
            {
                result = dvm_debug_local_events_recv(grant, call.after, (int)call.timeout, dvm_cancel_current());
                int cancelled = dvm_vfs_wait_end(wait);
                dvm_runtime_gc_native_enter(released);
                if (cancelled)
                {
                    result = 0;
                }
            }
        }
    }
    dvm_sys_scalar_result(&result, call.ret, sizeof(result));
}
