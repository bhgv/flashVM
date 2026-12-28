/* Copyright (c) 2026 bhgv
 * EN: Capture input and publish owned compiler outputs for the Dis builtin.
 * RU: Снимок входа и публикация собственных результатов компиляции для Dis.
 */
#include "lib9.h"
#include "isa.h"
#include "interp.h"
#include "runt.h"
#include "raise.h"
#include "kernel.h"
#include "fircompilermod.h"
#include "sys_capture.h"
#include "compiler_limbo.h"
#include "compiler_image.h"
#include "runtime_gc.h"
#include "shared_bytes.h"
#include "heap_hold.h"
#include "vfs/guest.h"
#include "vfs/native_wait.h"
#include "../../tools/limbo-bootstrap/host/workspace_io.h"
#include "../../common/debug/avm1_source.h"
#include "../../common/debug/abc_source.h"
#include <pthread.h>
#include <stddef.h>

extern char *dvm_runtime_file_path(String *name); /* Borrow validated UTF-8 while the frame is rooted. */
static pthread_mutex_t engine = PTHREAD_MUTEX_INITIALIZER; /* The bounded frontend has process-global state. */
/* EN: Exact target borrowed from the captured native call, never a guest pointer.
 * RU: Точная цель из скопированного нативного вызова, не указатель Dis. */
typedef struct
{
    WORD version;  /* Full native-cell version / Полноразмерная версия. */
    WORD encoding; /* Full native-cell encoding / Полноразмерный формат. */
} As3Target;


/* EN: Validate before narrowing native-cell values to the C compiler service.
 * RU: Проверить значения native-cell до сужения для сервиса C. */
static int valid_as3_target(const As3Target *target)
{
    return target->version >= 9 && target->version <= 13 &&
        (target->encoding == DVM_AS3_FWS || target->encoding == DVM_AS3_CWS ||
            (target->encoding == DVM_AS3_ZWS && target->version == 13));
}

#include "compiler_as3_namespace.inc"
#include "compiler_workspace.inc"

/* EN: Exact generated result tuple, copied for packed slots.
 * RU: Точный кортеж результата, копируемый для packed slots. */
typedef struct
{
    WORD stage;      /* Result stage from Fircompiler constants. */
    Array *artifact; /* [GC:] Caller-mapped fresh byte array. */
    Array *debug;    /* [GC:] Caller-mapped fresh debug byte array. */
    String *message; /* [GC:] Caller-mapped copied diagnostic. */
    WORD kind;       /* Source diagnostic enum, zero otherwise. */
    WORD line;       /* One-based source line, zero if absent. */
    WORD offset;     /* Zero-based byte offset, minus one if absent. */
    WORD length;     /* Exact diagnostic span bytes. */
    String *file;    /* [GC:] Copied diagnostic include path, or nil. */
    String *note;    /* [GC:] Copied text of the first located error, or nil. */
} CompilerResult;


/* [GC:] EN: Protected publisher borrows the rooted tuple and complete C output.
 * RU: Защищённая публикация заимствует rooted tuple и готовый результат C. */
typedef struct
{
    void *result;             /* Borrowed caller result, never retained after native return. */
    DvmCompileOutput *output; /* Borrowed C buffers; outer callback always disposes them. */
} CompilerBuild;


/* [GC:] EN: Clear all previous tuple roots before their destructors run. result is
 * borrowed, possibly packed caller storage. Reject malformed/multiply aliased
 * owners before mutation. No allocation or asynchronous work occurs.
 * RU: Обнулить корни result до деструкторов. Packed tuple заимствован;
 * неверные и кратные владельцы отвергаются до изменений, без аллокаций. */
static void clear_result(void *result)
{
    CompilerResult empty;
    void *owners[5];
    owners[0] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, artifact));
    owners[1] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, debug));
    owners[2] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, message));
    owners[3] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, file));
    owners[4] = dvm_sys_owner((uchar *)result + offsetof(CompilerResult, note));
    dvm_sys_owners(owners, sizeof(owners) / sizeof(owners[0]));
    memset(&empty, 0, sizeof(empty));
    empty.stage = DVM_COMPILE_RESOURCE;
    empty.offset = -1;
    empty.artifact = H;
    empty.debug = H;
    empty.message = H;
    empty.file = H;
    empty.note = H;
    memmove(result, &empty, sizeof(empty));
    destroy(owners[0]);
    destroy(owners[1]);
    destroy(owners[2]);
    destroy(owners[3]);
    destroy(owners[4]);
}


/* [GC:] EN: Copy native bytes into a new mapped VM array, rooting it before any
 * later allocation. slot is borrowed packed return storage; bytes/size are
 * bounded native input. Allocation exceptions are handled by the outer protect.
 * RU: Скопировать bytes/size в новый массив и укоренить его в slot.
 * Исключения аллокации обрабатывает внешний kprotect. */
static void publish_bytes(void *slot, const unsigned char *bytes, size_t size)
{
    Array *array;
    if (!size)
    {
        return;
    }
    array = H2D(Array *, heaparray(&Tbyte, size));
    memmove(slot, &array, sizeof(array));
    memmove(array->data, bytes, size);
}


/* [GC:] EN: Publish complete independently copied outputs under kprotect. argument
 * is a borrowed C builder. Return one after all allocations; success stage is
 * written last so partial construction can never advertise a successful build.
 * RU: Опубликовать собственные копии из argument под kprotect.
 * Вернуть один после аллокаций; стадия успеха записывается последней. */
static int publish_result(void *argument)
{
    CompilerBuild *build = argument;
    DvmCompileOutput *output = build->output;
    WORD value;
    publish_bytes((uchar *)build->result + offsetof(CompilerResult, artifact), output->artifact, output->artifact_size);
    publish_bytes((uchar *)build->result + offsetof(CompilerResult, debug), output->debug, output->debug_size);
    retstr(output->message, (uchar *)build->result + offsetof(CompilerResult, message));
    if (output->file[0])
    {
        retstr(output->file, (uchar *)build->result + offsetof(CompilerResult, file));
    }
    if (output->note[0])
    {
        retstr(output->note, (uchar *)build->result + offsetof(CompilerResult, note));
    }
    value = output->kind;
    memmove((uchar *)build->result + offsetof(CompilerResult, kind), &value, sizeof(value));
    value = output->line;
    memmove((uchar *)build->result + offsetof(CompilerResult, line), &value, sizeof(value));
    value = output->offset;
    memmove((uchar *)build->result + offsetof(CompilerResult, offset), &value, sizeof(value));
    value = output->length;
    memmove((uchar *)build->result + offsetof(CompilerResult, length), &value, sizeof(value));
    value = output->stage;
    memmove(build->result, &value, sizeof(value));
    return 1;
}

/* [GC:] EN: Compile native-owned input outside the heap. group is a retained
 * caller namespace for the named profile, or NULL for the bounded library.
 * Cleans input/namespace before reentry; output retains only native copies.
 * RU: Компиляция копии входа вне кучи. group удерживает namespace для
 * именованного профиля либо NULL для библиотеки. Вход и namespace освобождаются
 * до возврата в кучу; в output остаются только копии C. */
static void compile_snapshot(const F_Fircompiler_compile *call, DVM_Namespace *group, const char *path,
                             unsigned char *source, size_t size, unsigned unit,
                             const DvmCompilerSources *overrides, const As3Target *target, DvmCompileOutput *output)
{
    DVM_VfsWait *wait = NULL;
    int released = group ? dvm_vfs_path_enter(&wait) : dvm_runtime_gc_native_try_leave();
    if (released >= 0)
    {
        if (call->language == 4 && group)
        {
            dvm_compile_limbo(group, path, source, size, call->optimize, overrides, output);
        }
        else
        {
            pthread_mutex_lock(&engine);
            if (unit)
            {
                dvm_compile_debug_actions(call->language, source, size, unit, output);
            }
            else if (path && call->language <= 2)
            {
                dvm_compile_avm1(group, path, source, size, call->language, call->target, call->optimize, overrides, output);
            }
            else if (path)
            {
                compile_as3(call, group, path, source, size, overrides, target, output);
            }
            else if (call->target == DVM_COMPILER_TARGET_DEBUG_SWF)
            {
                dvm_compile_debug_swf(call->language, source, size, output);
            }
            else
            {
                dvm_compile(call->language, call->target, call->optimize, source, size, output);
            }
            pthread_mutex_unlock(&engine);
        }
        if (dvm_vfs_wait_end(wait))
        {
            dvm_compile_dispose(output);
            output->stage = DVM_COMPILE_RESOURCE;
            output->kind = 0;
            output->line = 0;
            output->offset = -1;
            output->length = 0;
            output->file[0] = 0;
            output->note[0] = 0;
            strcpy(output->message, "NC64 compilation cancelled");
        }
    }
    else
    {
        strcpy(output->message, released == -2 ? "NC64 compilation cancelled" : "compiler admission unavailable");
    }
    free(source);
    dvm_namespace_release(group);
    if (released >= 0)
    {
        dvm_runtime_gc_native_enter(released);
    }
}


/* [GC:] EN: Validate a rooted call and take independent source/path copies.
 * Return output with native ownership; no guest pointer is used during I/O.
 * RU: Проверить rooted call и скопировать source/path. output владеет данными
 * C; во время I/O указатели на объекты Dis не используются. */
static void capture_source(const F_Fircompiler_compile *call, Array *files, int project,
    const As3Target *target, DvmCompileOutput *output)
{
    memset(output, 0, sizeof(*output));
    output->offset = -1;
    output->stage = DVM_COMPILE_INVALID;
    if ((project == 2 && (call->language < 1 || call->language > 2 ||
         (call->target != 2 && call->target != 3 && call->target != DVM_COMPILER_TARGET_DEBUG_SWF))) ||
        call->language < 1 || call->language > 4 || call->target < 1 ||
        call->target > DVM_COMPILER_TARGET_PROJECT_SOURCES ||
        (call->target == DVM_COMPILER_TARGET_PROJECT_SOURCES && (!project || call->language != 3)) ||
        (call->target == DVM_COMPILER_TARGET_DEBUG_SCENE && (!project || call->language != 3 || call->optimize)) ||
        (call->target == DVM_COMPILER_TARGET_SWF9 && call->language != 3) ||
        (call->optimize != 0 && call->optimize != 1))
    {
        strcpy(output->message, "invalid compiler request");
        return;
    }
    if (call->target == DVM_COMPILER_TARGET_DEBUG_SWF && (call->language > 3 || call->optimize))
    {
        strcpy(output->message, "debug movie compilation needs unoptimized ActionScript");
        return;
    }
    if (target && !valid_as3_target(target))
    {
        strcpy(output->message, "invalid AS3 SWF target or encoding");
        return;
    }
    if (target && !dvm_as3_target_available((unsigned)target->version, (DvmAs3Encoding)target->encoding))
    {
        output->stage = DVM_COMPILE_BACKEND;
        strcpy(output->message, "AS3 ZWS encoder unavailable");
        return;
    }
    DVM_NamespacePlan plan;
    DVM_Namespace *group = NULL;
    const char *path = NULL;
    if (call->path != H && D2H(call->path)->t != &Tstring)
    {
        error(exType);
    }
    unsigned unit = 0;
    if (call->target == DVM_COMPILER_TARGET_DEBUG_ACTIONS)
    {
        unit = debug_unit(call->path);
        if (!unit || (call->language != 1 && call->language != 2) || call->optimize)
        {
            strcpy(output->message, "debug frame compilation needs an AS1 or AS2 source unit");
            return;
        }
    }
    int named = call->language == 4 && call->target == 1 && call->path != H && call->path->len != 0;
    if (!named && !project && files != H)
    {
        strcpy(output->message, "editor source buffers require a project build");
        return;
    }
    if (named || project)
    {
        path = call->path == H ? NULL : dvm_runtime_file_path(call->path);
        if (project == 1 && (call->path == H || (path && !path[0])))
        {
            path = FVM_ABC_IDE_SOURCE;
        }
        if (!path || (project == 2 && path[0] != '/') || strlen(path) >= DVM_NS_PATH_LIMIT || strpbrk(path, "\r\n"))
        {
            strcpy(output->message, "invalid logical source path");
            return;
        }
        if (project)
        {
            strcpy(plan.path, path);
            path = plan.path;
        }
    }
    size_t size = 0;
    if (call->source != H)
    {
        if (D2H(call->source)->t != &Tarray || call->source->t == nil || call->source->t == H ||
            call->source->t->size != 1 || call->source->t->np != 0 || call->source->len < 0)
        {
            error(exType);
        }
        size = call->source->len;
    }
    const int abc = call->language == 3 &&
        (project || call->target == DVM_COMPILER_TARGET_SWF9 || call->target == DVM_COMPILER_TARGET_DEBUG_SWF);
    const size_t limit = named ? LIMBO_WORKSPACE_FILE : abc ? FIR_ABC_SOURCE_BYTES : DVM_COMPILER_MAX_SOURCE;
    if (size > limit)
    {
        output->stage = DVM_COMPILE_LIMIT;
        strcpy(output->message, abc ? "AS3 source exceeds 2 MiB" :
            named ? "source exceeds 2 MiB" : "source exceeds 64 KiB");
        return;
    }
    output->stage = DVM_COMPILE_RESOURCE;
    unsigned char *source = malloc(size ? size : 1);
    if (!source || (size && dvm_runtime_bytes_snapshot(call->source->data, source, size)))
    {
        free(source);
        strcpy(output->message, "could not capture compiler source");
        return;
    }
    if (named || (project && path[0] == '/'))
    {
        DVM_Namespace *active = dvm_namespace_current_group();
        group = active ? dvm_namespace_copy(active) : NULL;
        if (!group)
        {
            free(source);
            strcpy(output->message, "could not capture compiler namespace");
            return;
        }
        if (!dvm_namespace_plan(group, path, &plan) || plan.path[0] != '/' ||
            !plan.path[1] || strpbrk(plan.path, "\r\n"))
        {
            dvm_namespace_release(group);
            free(source);
            output->stage = DVM_COMPILE_INVALID;
            strcpy(output->message, "invalid logical project source path");
            return;
        }
    }
    DvmCompilerSources overrides = {0};
    if (!copy_overrides(files, named || project == 2 ? group : NULL, &overrides))
    {
        dispose_overrides(&overrides);
        free(source);
        dvm_namespace_release(group);
        strcpy(output->message, "could not capture the editor include buffers");
        return;
    }
    compile_snapshot(call, group, group ? plan.path : path, source, size, unit, &overrides, target, output);
    dispose_overrides(&overrides);
}


/* [GC:] EN: Compile a captured native frame and copy both outputs after reentry.
 * Native buffers are retired even on managed allocation failure.
 * RU: Собрать вызов из frame и скопировать оба результата после reentry.
 * Буферы C освобождаются и при ошибке управляемой аллокации. */
static void build_source(F_Fircompiler_compile *call, Array *files, int project, const As3Target *target)
{
    DvmCompileOutput output;
    CompilerBuild build;
    dvm_sys_owner(&call->source);
    dvm_sys_owner(&call->path);
    dvm_sys_owner(&files);
    clear_result(call->ret);
    capture_source(call, files, project, target, &output);
    build.result = call->ret;
    build.output = &output;
    if (!kprotect(publish_result, &build))
    {
        dvm_compile_dispose(&output);
        clear_result(call->ret);
        krethrow();
    }
    dvm_compile_dispose(&output);
}

#include "compiler_workspace_entry.inc"


/* EN: Exact generated link result, including one owned success buffer.
 * RU: Точный результат линковки с одним собственным буфером при успехе. */
typedef struct
{
    Array *movie;     /* [GC:] Owned SWF array, or nil. / Массив SWF либо nil. */
    String *message;  /* [GC:] Owned diagnostic, or nil. / Диагностика либо nil. */
} SceneLinkResult;


/* [GC:] EN: Clear result owners in aligned storage before releasing them.
 * RU: Обнулить владельцев результата до их освобождения. */
static void clear_scene(void *result)
{
    SceneLinkResult empty = {H, H};
    void *owners[2];
    owners[0] = dvm_sys_owner((uchar *)result + offsetof(SceneLinkResult, movie));
    owners[1] = dvm_sys_owner((uchar *)result + offsetof(SceneLinkResult, message));
    dvm_sys_owners(owners, 2);
    memcpy(result, &empty, sizeof(empty));
    destroy(owners[0]);
    destroy(owners[1]);
}


/* [GC:] EN: Copy complete native output to the mapped Dis result.
 * RU: Скопировать готовый нативный результат в mapped-результат Dis. */
static int publish_scene(void *argument)
{
    CompilerBuild *build = argument;
    DvmCompileOutput *output = build->output;
    if (output->artifact_size)
    {
        publish_bytes((uchar *)build->result + offsetof(SceneLinkResult, movie),
            output->artifact, output->artifact_size);
    }
    else
    {
        retstr(output->message, (uchar *)build->result + offsetof(SceneLinkResult, message));
    }
    return 1;
}


/* [GC:] EN: Snapshot plan while rooted; run SWL without retaining guest pointers.
 * RU: Скопировать укоренённый plan и вызвать SWL без указателей на данные Dis. */
static void capture_scene(const F_Fircompiler_scene *call, DvmCompileOutput *output)
{
    Array *plan = call->plan;
    if (plan == H)
    {
        strcpy(output->message, "empty scene plan");
        return;
    }
    if (D2H(plan)->t != &Tarray || plan->t == nil || plan->t == H ||
        plan->t->size != 1 || plan->t->np != 0 || plan->len < 0)
    {
        error(exType);
    }
    size_t size = plan->len;
    if (!size || size > DVM_SCENE_PLAN_LIMIT)
    {
        strcpy(output->message, "scene plan exceeds its byte budget or is empty");
        return;
    }
    unsigned char *source = malloc(size);
    if (!source || dvm_runtime_bytes_snapshot(plan->data, source, size))
    {
        free(source);
        strcpy(output->message, "could not capture scene plan");
        return;
    }
    int released = dvm_runtime_gc_native_try_leave();
    if (released >= 0)
    {
        if (call->mode == DVM_SCENE_IMAGE)
        {
            dvm_scene_image(source, size, output);
        }
        else
        {
            dvm_link_scene(source, size, call->mode, output);
        }
    }
    else
    {
        strcpy(output->message, "scene linker admission failed");
    }
    free(source);
    if (released >= 0)
    {
        dvm_runtime_gc_native_enter(released);
    }
}


/* [GC:] EN: Link one captured native frame and retire native output even when
 * the managed result allocation raises.
 * RU: Собрать один вызов и освободить нативный буфер даже при исключении аллокации. */
void Fircompiler_scene(void *frame)
{
    F_Fircompiler_scene call;
    DvmCompileOutput output = {0};
    CompilerBuild build;
    dvm_sys_capture(frame, &call, sizeof(call), offsetof(F_Fircompiler_scene, ret), sizeof(SceneLinkResult));
    dvm_sys_owner(&call.plan);
    clear_scene(call.ret);
    capture_scene(&call, &output);
    build.result = call.ret;
    build.output = &output;
    if (!kprotect(publish_scene, &build))
    {
        dvm_compile_dispose(&output);
        clear_scene(call.ret);
        krethrow();
    }
    dvm_compile_dispose(&output);
}


/* EN: Register the generated module only in explicitly linked compiler hosts.
 * No parameters/results, allocations beyond builtin registration or retained
 * parser contexts. Fail before exposing a mismatched native tuple contract.
 * RU: Зарегистрировать сгенерированный модуль в compiler host. Ошибка layout
 * возникает до публикации модуля; состояния парсера здесь нет. */
void dvm_compiler_initialize(void)
{
    F_Fircompiler_compile layout;
    F_Fircompiler_compileworkspace workspace;
    F_Fircompiler_compileproject project;
    F_Fircompiler_compileprojecttarget exact;
    F_Fircompiler_compilelegacy legacy;
    F_Fircompiler_scene scene;
    if (sizeof(*layout.ret) != sizeof(CompilerResult) || sizeof(*workspace.ret) != sizeof(CompilerResult) ||
        sizeof(*project.ret) != sizeof(CompilerResult) || sizeof(*exact.ret) != sizeof(CompilerResult) ||
        sizeof(*legacy.ret) != sizeof(CompilerResult) ||
        sizeof(*scene.ret) != sizeof(SceneLinkResult) ||
        builtinmod("$Fircompiler", Fircompilermodtab, Fircompilermodlen) == nil)
    {
        error("compiler module registration/layout failed");
    }
}
