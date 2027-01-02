/* Copyright (c) 2027 bhgv
 * [GC:] EN: Execute stateful stack module Functions from source-built ABC.
 * RU: Выполнить Function модуля стека с состоянием из ABC.
 */
#include "guest.hpp"
#include "flashvm/native_module.h"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "../../src/core/object_root_scope.hpp"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"stack ABC:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
struct Counters
{
    unsigned int opened; /* Opens / Открытия. */
    unsigned int closed; /* Releases / Освобождения. */
    int fail;            /* Reject construction / Отказ создания. */
};


/* [GC:] EN: Pass the leased function, null receiver and Number through ABC.
 * RU: Передать lease, получателя null и Number через ABC. */
bool exercise(FVM_Runtime *runtime,const char *path,FVM_ExecutionMode mode)
{
    FVM_Context *context=0;
    FVM_Object *root=0;
    FVM_NativeModule *module=0;
    Counters data={0,0,0};
    const Bytes image=film(51);
    CHECK(fvm_context_create(runtime,&context)==FVM_OK);
    CHECK(fvm_execution_set_mode(context,mode,0)==FVM_OK);
    CHECK(fvm_air_load_memory(context,FVM_AIR_51,&image[0],image.size())==FVM_OK);
    CHECK(fvm_standard_install(context)==FVM_OK && fvm_swf_root(context,&root)==FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,&data,&module)==FVM_OK);
    CHECK(fvm_native_module_register(module,0,0)==FVM_OK);
    FVM_Value args[3],out;
    CHECK(fvm_get_global(context,"moduleAdd",args)==FVM_OK && args[0].type==FVM_VALUE_OBJECT);
    {
        FVM_ObjectRootScope saved(context,args[0].object);
        fvm_value_undefined(args+1);
        args[1].type=FVM_VALUE_NULL;
        fvm_value_number(args+2,10);
        CHECK(guest(root,Direct,args,out)==FVM_OK && out.type==FVM_VALUE_NUMBER && out.number==10);
        CHECK(fvm_gc_collect(context,0)==FVM_OK);
        CHECK(guest(root,Direct,args,out)==FVM_OK && out.type==FVM_VALUE_NUMBER && out.number==11);
        CHECK(fvm_native_module_close(module)==FVM_OK && data.closed==1);
        CHECK(guest(root,Direct,args,out)==FVM_NOT_FOUND);
    }
    FVM_NativeModule *one=0,*two=0;
    FVM_Object *first=0,*second=0;
    CHECK(fvm_native_module_open(context,path,&data,&one)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,&data,&two)==FVM_OK);
    CHECK(fvm_native_module_object(one,&first)==FVM_OK);
    CHECK(fvm_native_extension_publish(context,"First",5,first)==FVM_OK);
    CHECK(fvm_native_module_object(two,&second)==FVM_OK && second!=first);
    CHECK(fvm_native_extension_publish(context,"Second",6,second)==FVM_OK);
    CHECK(fvm_get_global(context,"moduleTable",&out)!=FVM_OK || out.type==FVM_VALUE_UNDEFINED);
    CHECK(fvm_value_string(args,"First")==FVM_OK);
    CHECK(fvm_value_string(args+1,"moduleAdd")==FVM_OK);
    fvm_value_number(args+2,20);
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    CHECK(guest(root,ExtensionCall,args,out)==FVM_OK && out.type==FVM_VALUE_NUMBER && out.number==20);
    CHECK(guest(root,ExtensionCall,args,out)==FVM_OK && out.number==21);
    CHECK(fvm_value_string(args,"Second")==FVM_OK);
    CHECK(guest(root,ExtensionCall,args,out)==FVM_OK && out.number==20);
    CHECK(fvm_object_get(context,first,"moduleAdd",&out)==FVM_OK && out.type==FVM_VALUE_OBJECT);
    {
        FVM_ObjectRootScope saved(context,out.object);
        FVM_Object *function=out.object;
        CHECK(fvm_native_module_close(one)==FVM_OK && data.closed==2);
        CHECK(fvm_function_invoke(context,function,0,1,args+2,&out)==FVM_NOT_FOUND);
        CHECK(guest(root,ExtensionCall,args,out)==FVM_OK && out.number==21);
        CHECK(fvm_value_string(args,"First")==FVM_OK);
        CHECK(guest(root,ExtensionCall,args,out)==FVM_NOT_FOUND);
        CHECK(fvm_native_module_close(two)==FVM_OK && data.closed==3);
    }
    fvm_context_destroy(context);
    std::printf("PASS stack ABC mode=%d\n",mode);
    return true;
}
}


/* EN: Run both modes when supported. RU: Проверить оба доступных режима. */
int main(int argc,char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if (argc!=2 || fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    const bool ready=exercise(runtime,argv[1],FVM_EXECUTION_INTERPRETER) &&
        (!fvm_jit_available() || exercise(runtime,argv[1],FVM_EXECUTION_JIT));
    fvm_runtime_destroy(runtime);
    return ready ? 0 : 1;
}
