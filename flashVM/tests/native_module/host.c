/* Copyright (c) 2026 bhgv
 * [GC:] EN: Local native module API, no-link fixture and generation regression.
 * RU: API локальных модулей, независимая библиотека и проверка поколений.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1 /* RTLD_NOLOAD on glibc / RTLD_NOLOAD в glibc. */
#endif
#include "contract.h"
#include "flashvm/avm1.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/userdata.h"
#include <stdio.h>
#include <string.h>
#include <dlfcn.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr,"native module:%d: %s\n",__LINE__,#test); return 0; } } while (0)


/* EN: A capture from the correct owner survives until all leases close.
 * RU: Capture правильного владельца живёт до закрытия регистраций. */
static void collected(void *userdata)
{
    State *state = (State *)userdata;
    ++state->released;
}


/* EN: Independent replacement must outlive the module's displaced lease.
 * RU: Независимая замена переживает вытесненную регистрацию модуля. */
static FVM_Result replacement(FVM_Context *context, FVM_Object *receiver, unsigned int argc,
    const FVM_Value *argv, FVM_Value *out, void *userdata)
{
    (void)context;
    (void)receiver;
    (void)argc;
    (void)argv;
    (void)userdata;
    fvm_value_number(out, 123);
    return FVM_OK;
}


/* [GC:] EN: Execute the same AVM1 script in the real selected execution engine.
 * RU: Выполнить один скрипт AVM1 в реально выбранном движке. */
static int guest(FVM_Context *context, FVM_ExecutionMode mode)
{
    static const unsigned char code[] = {
        0x96,3,0,0,'r',0,
        0x96,5,0,7,2,0,0,0,
        0x96,5,0,7,1,0,0,0,
        0x96,11,0,0,'m','o','d','u','l','e','A','d','d',0,
        0x3d,0x1d,0
    };
    FVM_ExecutionStats before, after;
    FVM_Value out;
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    CHECK(fvm_execution_set_mode(context,mode,0) == FVM_OK);
    CHECK(fvm_execution_get_stats(context,&before) == FVM_OK);
    CHECK(fvm_avm1_execute(context,code,sizeof(code)) == FVM_OK);
    CHECK(fvm_get_global(context,"r",&out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 42);
    CHECK(fvm_execution_get_stats(context,&after) == FVM_OK && after.fallbacks == before.fallbacks);
    CHECK(mode == FVM_EXECUTION_JIT ? after.native_entries > before.native_entries :
        after.interpreter_entries > before.interpreter_entries);
    return 1;
}


/* [GC:] EN: Exercise invalid paths/descriptors, allocation-free revocation,
 * saved functions, replacement, both VM modes and repeated generations.
 * RU: Проверить неверные пути/дескрипторы, отзыв, сохранённые функции,
 * замены, оба режима VM и повторные поколения. */
static int exercise(FVM_Context *context, FVM_Context *other, const char *path,
    const char *wrong, const char *missing, State *state)
{
    FVM_NativeModule *sentinel;
    FVM_Value prior, current, displaced, second, out, argument;
    FVM_Object *foreign = NULL, *capture = NULL;
    unsigned int i;
    size_t count = 0, length = 0;
    const char *name = NULL;
    CHECK(fvm_object_create(other,&foreign) == FVM_OK && fvm_gc_pin(other,foreign) == FVM_OK);
    fvm_value_undefined(&prior);
    fvm_value_number(&argument,2);
    CHECK(fvm_native_module_open(context,path,state,&state->module) == FVM_OK && state->module);
    CHECK(fvm_native_module_export_count(state->module,&count) == FVM_OK && count == 3);
    CHECK(fvm_native_module_export_name(state->module,1,&name,&length) == FVM_OK &&
        length == 9 && memcmp(name,"moduleAdd",9) == 0);
    CHECK(fvm_native_module_export_name(state->module,2,&name,&length) == FVM_INVALID_ARGUMENT &&
        length == 9 && memcmp(name,"moduleAdd",9) == 0);
    CHECK(fvm_native_module_export_name(state->module,3,&name,&length) == FVM_INVALID_ARGUMENT &&
        length == 9 && memcmp(name,"moduleAdd",9) == 0);
    sentinel = state->module;
    CHECK(fvm_native_module_open(context,"relative.so",state,&sentinel) == FVM_INVALID_ARGUMENT &&
        sentinel == state->module);
    CHECK(fvm_native_module_open(context,"/flashvm_test_nonexistent_native_module.so",state,&sentinel) == FVM_NOT_FOUND &&
        sentinel == state->module);
    CHECK(fvm_native_module_open(context,wrong,state,&sentinel) == FVM_UNSUPPORTED && sentinel == state->module);
    CHECK(fvm_native_module_open(context,missing,state,&sentinel) == FVM_UNSUPPORTED && sentinel == state->module);
    CHECK(fvm_native_module_close(state->module) == FVM_OK);
    state->module = NULL;
    for (i = 0; i < 16; ++i)
    {
        CHECK(fvm_native_module_open(context,path,state,&state->module) == FVM_OK);
        CHECK(fvm_native_module_register(state->module,3,NULL) == FVM_INVALID_ARGUMENT);
        CHECK(fvm_native_module_register(state->module,2,NULL) == FVM_INVALID_ARGUMENT);
        CHECK(fvm_native_module_register(state->module,1,foreign) == FVM_INVALID_ARGUMENT);
        CHECK(fvm_object_create(context,&capture) == FVM_OK &&
            fvm_userdata_attach(context,capture,state,collected) == FVM_OK);
        CHECK(fvm_native_module_register(state->module,0,capture) == FVM_OK);
        CHECK(fvm_get_global(context,"moduleSecond",&second) == FVM_OK && second.type == FVM_VALUE_OBJECT &&
            fvm_gc_pin(context,second.object) == FVM_OK);
        CHECK(fvm_native_module_register(state->module,1,capture) == FVM_OK);
        CHECK(fvm_get_global(context,"moduleAdd",&displaced) == FVM_OK && displaced.type == FVM_VALUE_OBJECT &&
            fvm_gc_pin(context,displaced.object) == FVM_OK);
        CHECK(fvm_native_module_register(state->module,1,capture) == FVM_OK);
        CHECK(fvm_get_global(context,"moduleAdd",&current) == FVM_OK && current.type == FVM_VALUE_OBJECT &&
            fvm_gc_pin(context,current.object) == FVM_OK);
        if (prior.type == FVM_VALUE_OBJECT)
        {
            CHECK(fvm_function_invoke(context,prior.object,NULL,1,&argument,&out) == FVM_NOT_FOUND);
            CHECK(fvm_gc_unpin(context,prior.object) == FVM_OK);
        }
        CHECK(fvm_gc_collect(context,0) == FVM_OK && state->released == i);
        CHECK(guest(context,FVM_EXECUTION_INTERPRETER));
        if (fvm_jit_available())
        {
            CHECK(guest(context,FVM_EXECUTION_JIT));
        }
        CHECK(fvm_call(context,"moduleSecond",0,NULL,&out) == FVM_OK && out.type == FVM_VALUE_NUMBER &&
            out.number == 17);
        CHECK(fvm_function_invoke(context,displaced.object,NULL,1,&argument,&out) == FVM_OK && out.number == 42);
        CHECK(fvm_register_function(context,"moduleAdd",replacement,NULL) == FVM_OK);
        CHECK(fvm_native_module_close(state->module) == FVM_OK);
        state->module = NULL;
        CHECK(fvm_call(context,"moduleAdd",1,&argument,&out) == FVM_OK && out.number == 123);
        CHECK(fvm_get_global(context,"moduleSecond",&out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED);
#ifdef RTLD_NOLOAD
        CHECK(!dlopen(path,RTLD_NOLOAD | RTLD_NOW));
#endif
        CHECK(fvm_function_invoke(context,second.object,NULL,0,NULL,&out) == FVM_NOT_FOUND);
        CHECK(fvm_gc_unpin(context,second.object) == FVM_OK);
        CHECK(fvm_function_invoke(context,current.object,NULL,1,&argument,&out) == FVM_NOT_FOUND);
        CHECK(fvm_function_invoke(context,displaced.object,NULL,1,&argument,&out) == FVM_NOT_FOUND);
        CHECK(fvm_gc_unpin(context,displaced.object) == FVM_OK);
        CHECK(fvm_gc_collect(context,0) == FVM_OK && state->released == i + 1);
        prior = current;
    }
    CHECK(fvm_gc_unpin(context,prior.object) == FVM_OK && fvm_gc_unpin(other,foreign) == FVM_OK);
    CHECK(state->blocked == 16 * (fvm_jit_available() ? 3U : 2U));
    return 1;
}


/* EN: Keep all owner and handle state available to the failure path.
 * RU: Сохранить владельцев и handles для очистки при ошибке. */
typedef struct OwnerFixture
{
    FVM_Context *first;          /* First owner / Первый владелец. */
    FVM_Context *second;         /* Independent owner / Независимый владелец. */
    State a;                   /* First registered module / Первый модуль. */
    State b;                   /* Second registered module / Второй модуль. */
    FVM_NativeModule *middle;   /* Removed before teardown / Удалён до очистки. */
    FVM_NativeModule *empty;    /* No registrations / Без регистраций. */
    unsigned int finalized;    /* Capture finalization count / Число финализаций. */
    FVM_Result close_status;    /* Reentrant close result / Результат вложенного close. */
} OwnerFixture;


/* [GC:] EN: Capture finalizers must not unload code during owner teardown.
 * RU: Финализатор capture не должен выгружать код во время очистки владельца. */
static void owner_finalized(void *userdata)
{
    OwnerFixture *f = (OwnerFixture *)userdata;
    ++f->finalized;
    f->close_status = fvm_native_module_close(f->a.module);
}


/* [GC:] EN: Exercise intrusive list removal, owner-first teardown and shared
 * OS-library lifetime, without retaining any dead context pointer.
 * RU: Проверить удаление из списка, уничтожение владельца первым и время
 * жизни общей библиотеки ОС без ссылки на уничтоженный контекст. */
static int owner_exercise(FVM_Runtime *runtime, const char *path, OwnerFixture *f)
{
    FVM_Object *capture = NULL;
    size_t count = 123, length = 8;
    const char *original = "sentinel";
    const char *name = original;
#ifdef RTLD_NOLOAD
    void *loaded;
#endif
    CHECK(fvm_context_create(runtime,&f->first) == FVM_OK);
    CHECK(fvm_context_create(runtime,&f->second) == FVM_OK);
    CHECK(fvm_native_module_open(f->first,path,&f->a,&f->a.module) == FVM_OK);
    CHECK(fvm_native_module_open(f->first,path,NULL,&f->middle) == FVM_OK);
    CHECK(fvm_native_module_open(f->first,path,NULL,&f->empty) == FVM_OK);
    CHECK(fvm_native_module_close(f->middle) == FVM_OK);
    f->middle = NULL;
    CHECK(fvm_native_module_open(f->second,path,&f->b,&f->b.module) == FVM_OK);
    CHECK(fvm_object_create(f->first,&capture) == FVM_OK &&
        fvm_userdata_attach(f->first,capture,f,owner_finalized) == FVM_OK);
    CHECK(fvm_native_module_register(f->a.module,1,capture) == FVM_OK);
    CHECK(fvm_native_module_register(f->b.module,1,NULL) == FVM_OK);
    CHECK(guest(f->first,FVM_EXECUTION_INTERPRETER));
    CHECK(guest(f->second,FVM_EXECUTION_INTERPRETER));
    if (fvm_jit_available())
    {
        CHECK(guest(f->first,FVM_EXECUTION_JIT));
        CHECK(guest(f->second,FVM_EXECUTION_JIT));
    }
    fvm_context_destroy(f->first);
    f->first = NULL;
    CHECK(f->finalized == 1 && f->close_status == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_module_export_count(f->a.module,&count) == FVM_INVALID_ARGUMENT && count == 123);
    CHECK(fvm_native_module_export_name(f->a.module,1,&name,&length) == FVM_INVALID_ARGUMENT &&
        name == original && length == 8);
    CHECK(fvm_native_module_register(f->a.module,1,NULL) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_module_register(f->empty,1,NULL) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_module_close(f->a.module) == FVM_OK);
    f->a.module = NULL;
    CHECK(fvm_native_module_close(f->empty) == FVM_OK);
    f->empty = NULL;
#ifdef RTLD_NOLOAD
    loaded = dlopen(path,RTLD_NOLOAD | RTLD_NOW);
    CHECK(loaded && dlclose(loaded) == 0);
#endif
    CHECK(guest(f->second,FVM_EXECUTION_INTERPRETER));
    if (fvm_jit_available())
    {
        CHECK(guest(f->second,FVM_EXECUTION_JIT));
    }
    fvm_context_destroy(f->second);
    f->second = NULL;
    CHECK(fvm_native_module_register(f->b.module,1,NULL) == FVM_INVALID_ARGUMENT);
#ifdef RTLD_NOLOAD
    loaded = dlopen(path,RTLD_NOLOAD | RTLD_NOW);
    CHECK(loaded && dlclose(loaded) == 0);
#endif
    CHECK(fvm_native_module_close(f->b.module) == FVM_OK);
    f->b.module = NULL;
#ifdef RTLD_NOLOAD
    CHECK(!dlopen(path,RTLD_NOLOAD | RTLD_NOW));
#endif
    return 1;
}


/* [GC:] EN: Always clean up before dropping borrowed fixture userdata.
 * RU: Всегда выполнить очистку до освобождения заимствованного userdata. */
static int owners(FVM_Runtime *runtime, const char *path)
{
    OwnerFixture f;
    int ok;
    memset(&f,0,sizeof(f));
    f.a.close = fvm_native_module_close;
    f.b.close = fvm_native_module_close;
    ok = owner_exercise(runtime,path,&f);
    if (f.first)
    {
        fvm_context_destroy(f.first);
    }
    if (f.second)
    {
        fvm_context_destroy(f.second);
    }
    if (f.a.module && fvm_native_module_close(f.a.module) != FVM_OK)
    {
        ok = 0;
    }
    if (f.b.module && fvm_native_module_close(f.b.module) != FVM_OK)
    {
        ok = 0;
    }
    if (f.middle && fvm_native_module_close(f.middle) != FVM_OK)
    {
        ok = 0;
    }
    if (f.empty && fvm_native_module_close(f.empty) != FVM_OK)
    {
        ok = 0;
    }
    printf("Native module owner teardown: finalized=%u, independent owner entries=%u: %s\n",
        f.finalized,f.b.calls,ok?"PASS":"FAIL");
    return ok;
}


/* EN: Keep the module state alive until owner teardown. RU: Сохранить состояние модуля до закрытия владельца. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = NULL;
    FVM_Context *context = NULL, *other = NULL;
    State state;
    int ok;
    memset(&state,0,sizeof(state));
    state.close = fvm_native_module_close;
    if (argc != 4 || fvm_config_init(&config) != FVM_OK ||
        fvm_runtime_create(&config,&runtime) != FVM_OK)
    {
        return 1;
    }
    ok = fvm_context_create(runtime,&context) == FVM_OK && fvm_context_create(runtime,&other) == FVM_OK &&
        exercise(context,other,argv[1],argv[2],argv[3],&state);
    if (state.module && fvm_native_module_close(state.module) != FVM_OK)
    {
        ok = 0;
    }
    if (other)
    {
        fvm_context_destroy(other);
    }
    if (context)
    {
        fvm_context_destroy(context);
    }
    ok = ok && owners(runtime,argv[1]);
    fvm_runtime_destroy(runtime);
    printf("Native module: 16 generations, blocked active closes=%u, captured releases=%u, JIT=%d: %s\n",
        state.blocked,state.released,fvm_jit_available(),ok?"PASS":"FAIL");
    return ok ? 0 : 1;
}
