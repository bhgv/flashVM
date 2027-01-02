/* Copyright (c) 2027 bhgv
 * [GC:] EN: Inject allocation faults during native module object assembly and publication.
 * RU: Внести отказы выделения при сборке объекта и публикации расширения.
 */
#include "flashvm/native_module.h"
#include "../../src/core/runtime.hpp"
#include "../../src/core/object_root_scope.hpp"
#include <cstdlib>
#include <cstdio>
#include <new>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"module allocation:%d: %s\n",__LINE__,#test); return false; } } while (0)

static long allowance=-1; /* Remaining successful allocations; -1 disables / Остаток, -1 отключает. */


/* EN: Fail one subsequent allocation and all further allocations until reset.
 * RU: Отказать в следующем и дальнейших выделениях до сброса. */
void *operator new(std::size_t size) throw(std::bad_alloc)
{
    if (allowance==0)
    {
        throw std::bad_alloc();
    }
    if (allowance>0)
    {
        --allowance;
    }
    void *result=std::malloc(size ? size : 1);
    if (!result)
    {
        throw std::bad_alloc();
    }
    return result;
}


/* EN: Release memory obtained by the injected allocator.
 * RU: Освободить память от проверочного аллокатора. */
void operator delete(void *pointer) throw()
{
    std::free(pointer);
}


/* EN: Apply the same allocation boundary to arrays.
 * RU: Та же граница отказа для массивов. */
void *operator new[](std::size_t size) throw(std::bad_alloc)
{
    return ::operator new(size);
}


/* EN: Release arrays obtained from the injected allocator.
 * RU: Освободить массив от проверочного аллокатора. */
void operator delete[](void *pointer) throw()
{
    ::operator delete(pointer);
}


/* EN: Return null on a nonthrowing allocation failure.
 * RU: Вернуть null при отказе выделения без исключения. */
void *operator new(std::size_t size,const std::nothrow_t &) throw()
{
    try
    {
        return ::operator new(size);
    }
    catch (...)
    {
        return 0;
    }
}


/* EN: Paired release for nothrow construction failure.
 * RU: Парное освобождение при отказе конструктора nothrow. */
void operator delete(void *pointer,const std::nothrow_t &) throw()
{
    ::operator delete(pointer);
}


/* EN: Nonthrowing array allocation under the same fault boundary.
 * RU: Выделить массив без исключения под той же границей отказа. */
void *operator new[](std::size_t size,const std::nothrow_t &) throw()
{
    try
    {
        return ::operator new[](size);
    }
    catch (...)
    {
        return 0;
    }
}


/* EN: Paired release for failed nothrow array construction.
 * RU: Парное освобождение при отказе конструктора массива. */
void operator delete[](void *pointer,const std::nothrow_t &) throw()
{
    ::operator delete[](pointer);
}


/* [GC:] EN: Exercise one exact allocation boundary with an older saved lease.
 * RU: Проверить одну границу выделения при наличии прежнего сохранённого lease. */
static bool attempt(FVM_Runtime *runtime,const char *path,long boundary,bool &success)
{
    FVM_Context *context=0;
    FVM_NativeModule *module=0;
    FVM_Object *saved=0;
    unsigned int counter=0;
    CHECK(fvm_context_create(runtime,&context)==FVM_OK);
    CHECK(fvm_native_module_open(context,path,&counter,&module)==FVM_OK);
    CHECK(fvm_native_module_function(module,0,0,&saved)==FVM_OK);
    {
        FVM_ObjectRootScope root(context,saved);
        FVM_Object *object=saved;
        const size_t before=context->native_leases.size();
        allowance=boundary;
        const FVM_Result status=fvm_native_module_object(module,&object);
        allowance=-1;
        success=status==FVM_OK;
        if (success)
        {
            CHECK(object!=saved && context->native_leases.size()==before+2);
            FVM_ObjectRootScope keep(context,object);
            FVM_Value result;
            CHECK(fvm_object_call(context,object,"inc",0,0,&result)==FVM_OK && result.number==1);
        }
        else
        {
            CHECK(status==FVM_OUT_OF_MEMORY && object==saved && context->native_leases.size()==before);
        }
        CHECK(fvm_gc_collect(context,0)==FVM_OK);
        FVM_Value result;
        CHECK(fvm_function_invoke(context,saved,0,0,0,&result)==FVM_OK && result.number==(success?2:1));
        CHECK(fvm_native_module_close(module)==FVM_OK && context->native_leases.empty());
    }
    fvm_context_destroy(context);
    return true;
}


/* [GC:] EN: Test initial publication at each boundary, with an old namespace
 * absent. On error no namespace must be published; retry after resetting fault.
 * RU: Проверить первичную публикацию при каждом отказе. При ошибке пространство
 * отсутствует; повторить после сброса отказа. */
static bool publication(FVM_Runtime *runtime,long boundary,bool &success)
{
    FVM_Context *context=0;
    FVM_Object *object=0;
    CHECK(fvm_context_create(runtime,&context)==FVM_OK);
    CHECK(fvm_native_extension_create(context,&object)==FVM_OK);
    {
        FVM_ObjectRootScope keep(context,object);
        allowance=boundary;
        const FVM_Result status=fvm_native_extension_publish(context,"Counter",7,object);
        allowance=-1;
        success=status==FVM_OK;
        if (!success)
        {
            CHECK(status==FVM_OUT_OF_MEMORY);
            CHECK(!context->global->properties.get("Extensions"));
            CHECK(fvm_native_extension_publish(context,"Counter",7,object)==FVM_OK);
        }
        CHECK(fvm_gc_collect(context,0)==FVM_OK);
        CHECK(fvm_native_extension_unpublish(context,"Counter",7,object)==FVM_OK);
    }
    fvm_context_destroy(context);
    return true;
}


/* EN: Sweep all failure positions, including allocations of optional GC mirrors.
 * RU: Пройти границы отказов, включая выделения необязательного зеркала GC. */
int main(int argc,char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime=0;
    if (argc!=2 || fvm_config_init(&config)!=FVM_OK || fvm_runtime_create(&config,&runtime)!=FVM_OK)
    {
        return 1;
    }
    size_t failures=0,publication_failures=0;
    bool success=false,ready=true;
    for (long i=0;i<256 && ready;++i)
    {
        ready=attempt(runtime,argv[1],i,success);
        if (!success)
        {
            ++failures;
        }
    }
    for (long i=0;i<64 && ready;++i)
    {
        ready=publication(runtime,i,success);
        if (!success)
        {
            ++publication_failures;
        }
    }
    fvm_runtime_destroy(runtime);
    std::printf("Assembly failures=%lu publication failures=%lu\n",static_cast<unsigned long>(failures),
        static_cast<unsigned long>(publication_failures));
    return ready && failures && publication_failures && success ? 0 : 1;
}
