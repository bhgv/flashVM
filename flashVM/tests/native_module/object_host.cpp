/* Copyright (c) 2027 bhgv
 * [GC:] EN: Verify complete native namespaces, isolated state and rollback.
 * RU: Проверить полные пространства, независимое состояние и откат.
 */
#include "flashvm/native_module.h"
#include "../../src/core/runtime.hpp"
#include "../../src/core/object_root_scope.hpp"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"module object:%d: %s\n",__LINE__,#test); return false; } } while (0)


/* [GC:] EN: Use two V1 opens with separate userdata, replacing a published name
 * and closing the old handle without invalidating the replacement.
 * RU: Два открытия V1 с разными userdata; замена имени и закрытие прежнего
 * handle без отзыва новой регистрации. */
static bool valid(FVM_Context *context, const char *path)
{
    unsigned int first_count=0,second_count=0;
    FVM_NativeModule *one=0,*two=0;
    FVM_Object *first=0,*second=0;
    FVM_Value out;
    CHECK(fvm_native_module_open(context,path,&first_count,&one)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,&second_count,&two)==FVM_OK);
    CHECK(fvm_native_module_object(one,&first)==FVM_OK);
    FVM_ObjectRootScope keep_first(context,first);
    CHECK(fvm_native_extension_publish(context,"Counter",7,first)==FVM_OK);
    CHECK(fvm_native_module_object(two,&second)==FVM_OK && second!=first);
    FVM_ObjectRootScope keep_second(context,second);
    CHECK(fvm_native_extension_publish(context,"Counter",7,second)==FVM_OK);
    CHECK(fvm_native_extension_unpublish(context,"Counter",7,first)==FVM_NOT_FOUND);
    CHECK(fvm_object_call(context,first,"inc",0,0,&out)==FVM_OK && out.number==1);
    CHECK(fvm_object_call(context,first,"next",0,0,&out)==FVM_OK && out.number==2);
    CHECK(fvm_object_call(context,second,"inc",0,0,&out)==FVM_OK && out.number==1);
    CHECK(fvm_object_get(context,first,"inc",&out)==FVM_OK && out.type==FVM_VALUE_OBJECT);
    FVM_Object *saved=out.object;
    FVM_ObjectRootScope keep_method(context,saved);
    CHECK(fvm_native_module_close(one)==FVM_OK);
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    CHECK(fvm_function_invoke(context,saved,0,0,0,&out)==FVM_NOT_FOUND);
    CHECK(fvm_object_call(context,second,"next",0,0,&out)==FVM_OK && out.number==2);
    CHECK(fvm_native_extension_unpublish(context,"Counter",7,second)==FVM_OK);
    CHECK(fvm_native_extension_unpublish(context,"Counter",7,second)==FVM_NOT_FOUND);
    CHECK(fvm_native_module_close(two)==FVM_OK);
    CHECK(first_count==2 && second_count==2 && context->native_leases.empty());
    return true;
}


/* [GC:] EN: An invalid second export must revoke only the newly built prefix.
 * RU: Ошибочный второй экспорт отзывает только новый префикс регистраций. */
static bool invalid(FVM_Context *context, const char *path)
{
    unsigned int counter=0;
    FVM_NativeModule *module=0;
    FVM_Object *saved=0;
    FVM_Value out;
    CHECK(fvm_native_module_open(context,path,&counter,&module)==FVM_OK);
    CHECK(fvm_native_module_function(module,0,0,&saved)==FVM_OK);
    FVM_ObjectRootScope keep(context,saved);
    const size_t before=context->native_leases.size();
    FVM_Object *object=saved;
    CHECK(fvm_native_module_object(module,&object)==FVM_INVALID_ARGUMENT && object==saved);
    CHECK(context->native_leases.size()==before);
    CHECK(fvm_gc_collect(context,0)==FVM_OK);
    CHECK(fvm_function_invoke(context,saved,0,0,0,&out)==FVM_OK && out.number==1);
    CHECK(fvm_native_module_close(module)==FVM_OK && context->native_leases.empty());
    CHECK(fvm_function_invoke(context,saved,0,0,0,&out)==FVM_NOT_FOUND);
    return true;
}


/* EN: Generic linked callback uses the host's independent userdata.
 * RU: Встроенный callback использует независимое userdata хоста. */
static FVM_Result linked(FVM_Context *,FVM_Object *,unsigned int,const FVM_Value *,FVM_Value *out,void *data)
{
    unsigned int *count=static_cast<unsigned int *>(data);
    fvm_value_number(out,++*count);
    return FVM_OK;
}


/* [GC:] EN: Create an ordinary extension object without any DSO, attach an
 * existing private lease and check cross-owner publication is rejected.
 * RU: Создать Object без DSO, привязать существующий lease и проверить отказ
 * при попытке публикации у другого владельца. */
static bool linked_object(FVM_Runtime *runtime,FVM_Context *context)
{
    FVM_Context *foreign=0;
    FVM_Object *object=0,*method=0;
    FVM_NativeLease lease=0;
    unsigned int counter=0;
    FVM_Value value;
    CHECK(fvm_context_create(runtime,&foreign)==FVM_OK);
    CHECK(fvm_native_extension_create(context,&object)==FVM_OK);
    FVM_ObjectRootScope keep_object(context,object);
    CHECK(fvm_native_lease_create(context,linked,&counter,0,&method,&lease)==FVM_OK);
    FVM_ObjectRootScope keep_method(context,method);
    fvm_value_undefined(&value);
    value.type=FVM_VALUE_OBJECT;
    value.object=method;
    CHECK(fvm_object_set(context,object,"inc",&value)==FVM_OK);
    FVM_Value conflict;
    fvm_value_number(&conflict,77);
    CHECK(fvm_set_global(foreign,"Extensions",&conflict)==FVM_OK);
    FVM_Object *foreign_object=0;
    CHECK(fvm_native_extension_create(foreign,&foreign_object)==FVM_OK);
    CHECK(fvm_native_extension_publish(foreign,"Linked",6,foreign_object)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_get_global(foreign,"Extensions",&conflict)==FVM_OK && conflict.number==77);
    CHECK(fvm_native_extension_publish(foreign,"Linked",6,object)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_extension_publish(context,"Linked",6,object)==FVM_OK);
    CHECK(fvm_native_extension_publish(context,"__proto__",9,object)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_native_extension_publish(context,"0",1,object)==FVM_INVALID_ARGUMENT);
    CHECK(fvm_object_call(context,object,"inc",0,0,&value)==FVM_OK && value.number==1);
    CHECK(fvm_native_lease_revoke(context,lease)==FVM_OK);
    CHECK(fvm_object_call(context,object,"inc",0,0,&value)==FVM_NOT_FOUND);
    CHECK(fvm_native_extension_unpublish(context,"Linked",6,object)==FVM_OK);
    fvm_context_destroy(foreign);
    return true;
}


/* EN: Run against real shared libraries and the linked path.
 * RU: Проверить реальные разделяемые библиотеки и встроенный путь. */
int main(int argc,char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    FVM_Context *context=0;
    if (argc!=4 || fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK ||
        fvm_context_create(runtime,&context)!=FVM_OK)
    {
        return 1;
    }
    const bool ready=valid(context,argv[1]) && invalid(context,argv[2]) && invalid(context,argv[3]) &&
        linked_object(runtime,context);
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    if (ready)
    {
        std::puts("PASS V1, duplicate, reserved, replacement, linked extensions");
    }
    return ready ? 0 : 1;
}
