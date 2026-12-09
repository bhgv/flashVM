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
#include "vfs/launch/runtime.h"
#include "runt.h"
#include "shared_bytes.h"
#include "sys_capture.h"
#include <stdio.h>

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
    int opened = dvm_limbo_source(group, plan.path, &source, &size);
    DvmCompileOutput output = {0};
    SblMap *symbols = NULL;
    char symbol_error[192] = "";
    if (opened == 1)
    {
        dvm_compile_limbo(group, plan.path, source, size, 0, &output);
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
} DraftLaunch;


/* [GC:] EN: Parse one private image and register a child through the normal hosted launcher.
 * RU: Разобрать частный образ и зарегистрировать потомка штатным механизмом запуска. */
static int launch_draft(void *state)
{
    DraftLaunch *draft = state;
    Dir metadata = {0};
    DVM_LaunchCompletion completion = {0};
    draft->module = parsemod("/.ide-buffer.dis", draft->image, draft->size, &metadata);
    if (!draft->module)
    {
        return 0;
    }
    return dvm_runtime_launch_child(draft->module, NULL, &completion) != NULL;
}


/* [GC:] EN: Copy the input while rooted, then launch without retaining the editor's byte array.
 * RU: Скопировать вход под корнем, затем запустить без удержания массива редактора. */
void Limboscript_run(void *frame)
{
    F_Limboscript_run call;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Limboscript_run, ret), sizeof(*call.ret));
    dvm_sys_owner(&call.image);
    DraftLaunch draft = {0};
    Array *image = call.image;
    WORD started = 0;
    if (image != H && D2H(image)->t == &Tarray && image->t && image->t != H &&
        image->t->size == 1 && image->t->np == 0 && image->len > 0 && image->len <= 2 * 1024 * 1024)
    {
        draft.size = image->len;
        draft.image = malloc(draft.size);
        if (draft.image && !dvm_runtime_bytes_snapshot(image->data, draft.image, draft.size))
        {
            started = kprotect(launch_draft, &draft) != 0;
            if (draft.module)
            {
                unload(draft.module);
            }
        }
        free(draft.image);
    }
    dvm_sys_scalar_result(&started, call.ret, sizeof(started));
}
