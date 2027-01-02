/* Copyright (c) 2027 bhgv
 * [GC:] EN: Exercise v2 module state, stack results and lease lifetime.
 * RU: Проверить состояние модуля v2, результаты стека и срок lease.
 */
#include "flashvm/native_module.h"
#include "flashvm/avm1.h"
#include "flashvm/jit.h"
#include "flashvm/execution_mode.h"
#include <stdio.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr,"stack module:%d: %s\n",__LINE__,#test); return 0; } } while (0)

typedef struct Counters
{
    unsigned int opened; /* Successful opens / Успешные открытия. */
    unsigned int closed; /* Releases / Освобождения. */
    int fail;            /* Reject construction / Отказ создания. */
} Counters;


/* EN: Call an export from AVM1 on the selected execution path.
 * RU: Вызвать экспорт из AVM1 в выбранном режиме исполнения. */
static int guest(FVM_Context *context,FVM_ExecutionMode mode,double expected)
{
    static const unsigned char code[] = {
        0x96,3,0,0,'r',0,
        0x96,5,0,7,2,0,0,0,
        0x96,5,0,7,1,0,0,0,
        0x96,11,0,0,'m','o','d','u','l','e','A','d','d',0,
        0x3d,0x1d,0
    };
    FVM_Value result;
    FVM_ExecutionStats before,after;
    before.struct_size=sizeof(before);
    after.struct_size=sizeof(after);
    CHECK(fvm_execution_set_mode(context,mode,0)==FVM_OK);
    CHECK(fvm_execution_get_stats(context,&before)==FVM_OK);
    CHECK(fvm_avm1_execute(context,code,sizeof(code))==FVM_OK);
    CHECK(fvm_get_global(context,"r",&result)==FVM_OK && result.type==FVM_VALUE_NUMBER && result.number==expected);
    CHECK(fvm_execution_get_stats(context,&after)==FVM_OK && before.fallbacks==after.fallbacks);
    CHECK(mode==FVM_EXECUTION_JIT ? after.native_entries>before.native_entries :
        after.interpreter_entries>before.interpreter_entries);
    return 1;
}


/* EN: AVM1 directly invokes Counter.moduleAdd(2) through CallMethod.
 * RU: AVM1 вызывает Counter.moduleAdd(2) через CallMethod. */
static int object_guest(FVM_Context *context,FVM_ExecutionMode mode,double expected)
{
    static const unsigned char code[] = {
        0x96,3,0,0,'r',0,
        0x96,5,0,7,2,0,0,0,
        0x96,5,0,7,1,0,0,0,
        0x96,9,0,0,'C','o','u','n','t','e','r',0,0x1c,
        0x96,11,0,0,'m','o','d','u','l','e','A','d','d',0,
        0x52,0x1d,0
    };
    FVM_Value result;
    FVM_ExecutionStats before,after;
    before.struct_size=sizeof(before);
    after.struct_size=sizeof(after);
    CHECK(fvm_execution_set_mode(context,mode,0)==FVM_OK);
    CHECK(fvm_execution_get_stats(context,&before)==FVM_OK);
    CHECK(fvm_avm1_execute(context,code,sizeof(code))==FVM_OK);
    CHECK(fvm_get_global(context,"r",&result)==FVM_OK && result.type==FVM_VALUE_NUMBER && result.number==expected);
    CHECK(fvm_execution_get_stats(context,&after)==FVM_OK && before.fallbacks==after.fallbacks);
    CHECK(mode==FVM_EXECUTION_JIT ? after.native_entries>before.native_entries :
        after.interpreter_entries>before.interpreter_entries);
    return 1;
}


/* [GC:] EN: Verify separate opens, failed construction and owner detach.
 * RU: Проверить независимые открытия, отказ и отсоединение владельца. */
static int exercise(const char *path)
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    FVM_Context *context=0;
    FVM_NativeModule *one=0,*two=0;
    FVM_Value value,arg;
    FVM_Object *saved=0,*object=0;
    Counters state={0,0,0};
    size_t i,count;
    CHECK(fvm_config_init(&config)==FVM_OK && fvm_runtime_create(&config,&runtime)==FVM_OK);
    CHECK(fvm_context_create(runtime,&context)==FVM_OK);
    state.fail=1;
    CHECK(fvm_native_module_open(context,path,&state,&one)==FVM_INVALID_ARGUMENT && !one);
    state.fail=0;
    CHECK(fvm_native_module_open(context,path,&state,&one)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,&state,&two)==FVM_OK);
    CHECK(state.opened==2 && !state.closed);
    CHECK(fvm_native_module_export_count(one,&count)==FVM_OK && count==3);
    for (i=0;i<count;++i)
    {
        CHECK(fvm_native_module_register(one,i,0)==FVM_OK);
    }
    CHECK(guest(context,FVM_EXECUTION_INTERPRETER,2));
    if (fvm_jit_available())
    {
        CHECK(guest(context,FVM_EXECUTION_JIT,3));
    }
    CHECK(fvm_native_module_function(two,0,0,&saved)==FVM_OK);
    CHECK(fvm_gc_pin(context,saved)==FVM_OK);
    fvm_value_number(&arg,5);
    CHECK(fvm_function_invoke(context,saved,0,1,&arg,&value)==FVM_OK && value.number==5);
    CHECK(fvm_call(context,"moduleInvalid",0,0,&value)==FVM_ERROR);
    CHECK(fvm_call(context,"moduleTable",0,0,&value)==FVM_OK && value.type==FVM_VALUE_OBJECT);
    CHECK(fvm_gc_pin(context,value.object)==FVM_OK);
    {
        FVM_Object *object=value.object;
        CHECK(fvm_gc_collect(context,0)==FVM_OK);
        CHECK(fvm_object_get(context,object,"value",&value)==FVM_OK && value.type==FVM_VALUE_STRING);
        CHECK(fvm_value_string_size(&value)==3 && !memcmp(value.string,"a\0b",3));
        CHECK(fvm_gc_unpin(context,object)==FVM_OK);
    }
    CHECK(fvm_native_module_close(one)==FVM_OK && state.closed==1);
    CHECK(fvm_function_invoke(context,saved,0,1,&arg,&value)==FVM_OK && value.number==6);
    CHECK(fvm_gc_unpin(context,saved)==FVM_OK);
    CHECK(fvm_native_module_object(two,&object)==FVM_OK);
    CHECK(fvm_native_extension_publish(context,"Counter",7,object)==FVM_OK);
    fvm_value_undefined(&value);
    value.type=FVM_VALUE_OBJECT;
    value.object=object;
    CHECK(fvm_set_global(context,"Counter",&value)==FVM_OK);
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    CHECK(fvm_object_call(context,object,"moduleAdd",1,&arg,&value)==FVM_OK && value.number==7);
    CHECK(fvm_object_call(context,object,"moduleInvalid",0,0,&value)==FVM_ERROR);
    CHECK(fvm_object_call(context,object,"moduleTable",0,0,&value)==FVM_OK && value.type==FVM_VALUE_OBJECT);
    CHECK(object_guest(context,FVM_EXECUTION_INTERPRETER,5));
    if (fvm_jit_available())
    {
        CHECK(object_guest(context,FVM_EXECUTION_JIT,6));
    }
    fvm_context_destroy(context);
    CHECK(state.closed==2);
    CHECK(fvm_native_module_close(two)==FVM_OK && state.closed==2);
    fvm_runtime_destroy(runtime);
    puts("PASS stateful stack module");
    return 1;
}


/* EN: Run against the actual independent DSO. RU: Проверить реальную библиотеку. */
int main(int argc,char **argv)
{
    return argc==2 && exercise(argv[1]) ? 0 : 1;
}
