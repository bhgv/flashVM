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
#include "runtime_gc.h"
#include "sblmap.h"
#include "vfs/guest.h"
#include "vfs/native_wait.h"
#include <pthread.h>
#include <stdio.h>

static pthread_mutex_t symbols_parser = PTHREAD_MUTEX_INITIALIZER; /* Generated parser is serialized. */


/* EN/RU: See script.h. / См. script.h. */
void dvm_script_symbols_free(SblMap *symbols)
{
    sblmap_destroy(symbols);
}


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
            pthread_mutex_lock(&symbols_parser);
            sblmap_parse(output.debug, output.debug_size, &symbols, symbol_error, sizeof(symbol_error));
            pthread_mutex_unlock(&symbols_parser);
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
        }
    }
    dvm_script_symbols_free(symbols);
    free(output.artifact);
    free(output.debug);
    return module;
}
