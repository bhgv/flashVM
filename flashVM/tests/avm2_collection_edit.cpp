/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise FP19 Array and Vector single-element edits in mixed domains.
 * RU: Проверить изменение Array и Vector в смешанных доменах FP19.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/table.h"
#include "flashvm/property.h"
#include "flashvm/jit.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "AVM2 edit:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

enum Method
{
    Insert = 1, /* Public insertion / Открытая вставка. */
    Remove,     /* Public removal / Открытое удаление. */
    Add,        /* AS3::insertAt / Вставка AS3. */
    Take,       /* AS3::removeAt / Удаление AS3. */
    Make,       /* Sparse array / Разреженный массив. */
    In,         /* Membership / Наличие. */
    Arity,      /* Extracted method / Извлечённый метод. */
    Short,      /* Invalid count / Неверная арность. */
    Long,       /* Excess argument / Лишний аргумент. */
    Convert,    /* Mutate from valueOf / Изменить при valueOf. */
    Shrink,     /* Coercion callback / Обработчик приведения. */
    End         /* Slot count / Число слотов. */
};
const unsigned char Counts[] = {0,3,2,3,2,0,2,1,2,3,1,0}; /* Formal counts / Число параметров. */


/* EN: Build actual public and AS3-namespace calls without an external SDK.
 * RU: Построить открытые вызовы и вызовы AS3 без внешнего SDK. */
Bytes film(unsigned char version)
{
    using namespace avm2_test;
    const char *names[] = {"insertAt","removeAt","insertAt","removeAt","length","2",
        "http://adobe.com/AS3/2006/builtin","1","0","valueOf","payload","arrayInsert","arrayRemove","add","take",
        "make","member","arity","shortCall","longCall","convert","shrink"};
    const unsigned char klass = sizeof(names)/sizeof(*names);
    const unsigned char prefix[] = {16,0,46,0,0,0,0,klass+1};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (unsigned int i = 0; i < klass; ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char ns[] = {3,0x16,0,0x08,7,0,klass+1};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i = 1; i <= klass; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == Add || i == Take ? 2 : 1);
        abc.push_back(i);
    }
    abc.push_back(End);
    for (unsigned int i = 0; i < End; ++i)
    {
        abc.push_back(Counts[i]);
        abc.insert(abc.end(),Counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(End-1+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
        const unsigned char closure[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),closure,closure+sizeof(closure));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char insert[] = {0xd1,0xd2,0xd3,0x46,Insert,2,0x48};
    const unsigned char remove[] = {0xd1,0xd2,0x46,Remove,1,0x48};
    const unsigned char add[] = {0xd1,0xd2,0xd3,0x46,Add,2,0x48};
    const unsigned char take[] = {0xd1,0xd2,0x46,Take,1,0x48};
    const unsigned char make[] = {0x56,0,0x2a,0x24,30,0x61,6,0x48};
    const unsigned char in[] = {0xd2,0xd1,0xb4,0x48};
    const unsigned char arity[] = {0xd1,0x66,Insert,0x66,5,0x48};
    const unsigned char short_call[] = {0xd1,0xd2,0x46,Insert,1,0x48};
    const unsigned char long_call[] = {0xd1,0xd2,0xd3,0x46,Remove,2,0x48};
    body(abc,Insert,3,4,1,1,insert,sizeof(insert));
    body(abc,Remove,2,3,1,1,remove,sizeof(remove));
    body(abc,Add,3,4,1,1,add,sizeof(add));
    body(abc,Take,2,3,1,1,take,sizeof(take));
    body(abc,Make,3,1,1,1,make,sizeof(make));
    body(abc,In,2,3,1,1,in,sizeof(in));
    body(abc,Arity,1,2,1,1,arity,sizeof(arity));
    body(abc,Short,2,3,1,1,short_call,sizeof(short_call));
    body(abc,Long,3,4,1,1,long_call,sizeof(long_call));
    const unsigned char convert[] = {0xd1,0x24,1,0x2c,Convert,0x60,End-1+Shrink,0x2c,Shrink,0xd1,0x55,2,0x46,Insert,2,0x48};
    const unsigned char shrink[] = {0xd0,0x66,Shrink,0x24,0,0x61,5,0x24,13,0x48};
    body(abc,Convert,6,2,1,1,convert,sizeof(convert));
    body(abc,Shrink,2,1,1,1,shrink,sizeof(shrink));
    return movie(abc,0,false,version);
}


/* [GC:] EN: Execute the closure from the retained domain.
 * RU: Выполнить замыкание удерживаемого домена. */
FVM_Result call(FVM_Object *clip, Method method, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value callback = plan->entries[0].state.values[method], receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,callback.object,receiver,Counts[method],args,1024*1024,0,work,out);
}


/* EN: Clear only the expected ActionScript error. / RU: Снять только ожидаемую ошибку AS. */
bool fault(FVM_Context *context, FVM_Result result, int expected = 0)
{
    FVM_Value error, id;
    CHECK(result == FVM_EXCEPTION && fvm_exception_get(context,&error) == FVM_OK &&
        error.type == FVM_VALUE_OBJECT && fvm_object_get(context,error.object,"errorID",&id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && (!expected || id.number == expected));
    return fvm_exception_clear(context) == FVM_OK;
}


/* [GC:] EN: The older caller must not see either new method on a shared receiver.
 * RU: Старый вызывающий не должен видеть новые методы общего получателя. */
bool visibility(FVM_Object *clip, FVM_Value receiver, bool expected)
{
    FVM_Value args[3], out;
    args[0] = receiver;
    fvm_value_string(&args[1],"insertAt");
    CHECK(call(clip,In,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !!out.boolean == expected);
    fvm_value_string(&args[1],"removeAt");
    CHECK(call(clip,In,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !!out.boolean == expected);
    if (expected)
    {
        CHECK(call(clip,Arity,args,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 2);
    }
    else
    {
        args[1] = number(0);
        args[2] = number(99);
        const int error = vector_value(clip->owner,receiver) ? 1069 : 1006;
        CHECK(fault(clip->owner,call(clip,Add,args,out),error));
        CHECK(fault(clip->owner,call(clip,Remove,args,out),error));
    }
    return true;
}


/* [GC:] EN: Distinguish holes from undefined and retain a self-reference.
 * RU: Отличать пропуски от undefined и удерживать ссылку на себя. */
bool sparse(FVM_Object *clip, FVM_Value receiver)
{
    FVM_Context *context = clip->owner;
    FVM_Value args[3], out;
    args[0] = receiver;
    args[1] = number(-1);
    args[2] = receiver;
    FVM_Object *array = receiver.object;
    CHECK(array->indexed.size() == 1 && array->indexed[2].number == 30);
    CHECK(fault(context,call(clip,Short,args,out),1063) && fault(context,call(clip,Long,args,out),1063));
    CHECK(call(clip,Insert,args,out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED &&
        fvm_gc_collect(context,0) == FVM_OK && array->indexed.size() == 2 &&
        array->indexed[2].object == array && array->indexed[3].number == 30);
    args[1] = number(-2);
    CHECK(call(clip,Take,args,out) == FVM_OK && out.type == FVM_VALUE_OBJECT &&
        out.object == array && array->indexed.size() == 1 && array->indexed[2].number == 30);
    args[1] = number(0);
    CHECK(call(clip,Remove,args,out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED &&
        array->indexed.size() == 1 && array->indexed[1].number == 30);
    args[1] = number(100);
    fvm_value_undefined(&args[2]);
    CHECK(call(clip,Add,args,out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED &&
        array->indexed.size() == 2 && array->indexed[2].type == FVM_VALUE_UNDEFINED);
    CHECK(call(clip,Remove,args,out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED);
    args[1] = number(-100);
    args[2] = number(10);
    CHECK(call(clip,Insert,args,out) == FVM_OK && array->indexed.size() == 3 &&
        array->indexed[0].number == 10 && array->indexed[2].number == 30);
    CHECK(fvm_object_get(context,array,"length",&out) == FVM_OK && out.number == 4);
    return true;
}


/* [GC:] EN: Typed conversion, fixed and range errors, generic payloads and GC.
 * RU: Приведение типов, fixed, ошибки границ, произвольные значения и GC. */
bool typed(FVM_Object *clip, FVM_Value receiver, Type type)
{
    FVM_Context *context = clip->owner;
    VectorValue *v = vector_value(context,receiver);
    CHECK(v && v->elements.empty());
    FVM_Value args[3], out;
    args[0] = receiver;
    args[1] = number(0);
    args[2] = number(12.75);
    CHECK(fault(context,call(clip,Remove,args,out),1125) && fault(context,call(clip,Short,args,out),1063) &&
        fault(context,call(clip,Long,args,out),1063) && v->elements.empty());
    if (type == VectorNestedIntType)
    {
        CHECK(fault(context,call(clip,Add,args,out)) && v->elements.empty());
        CHECK(new_vector(context,VectorIntType,1,false,args[2]) == FVM_OK);
    }
    else if (type == VectorAnyType || type == VectorObjectType)
    {
        args[2] = receiver;
    }
    else if (type == VectorUIntType)
    {
        args[2] = number(-1.5);
    }
    CHECK(call(clip,Insert,args,out) == FVM_OK && out.type == FVM_VALUE_UNDEFINED && v->elements.size() == 1);
    CHECK(fvm_gc_collect(context,0) == FVM_OK);
    v->fixed = true;
    CHECK(fault(context,call(clip,Remove,args,out),1126) && fault(context,call(clip,Add,args,out),1126) &&
        v->elements.size() == 1);
    v->fixed = false;
    const FVM_Value first = v->elements[0];
    args[1] = number(-2);
    CHECK(fault(context,call(clip,Take,args,out),1125) && v->elements.size() == 1);
    args[1] = number(-1.5);
    CHECK(call(clip,Add,args,out) == FVM_OK && v->elements.size() == 2);
    args[1] = number(4294967297.0);
    CHECK(call(clip,Take,args,out) == FVM_OK && v->elements.size() == 1 && first.type == out.type);
    if (type == VectorAnyType || type == VectorObjectType || type == VectorNestedIntType)
    {
        CHECK(out.type == FVM_VALUE_OBJECT && out.object == args[2].object);
    }
    else if (type == VectorStringType)
    {
        CHECK(load_name(out,"12.75"));
    }
    else
    {
        CHECK(out.type == FVM_VALUE_NUMBER && out.number ==
            (type == VectorUIntType ? 4294967295.0 : type == VectorIntType ? 12 : 12.75));
    }
    args[1] = number(-1);
    if (type == VectorIntType)
    {
        CHECK(call(clip,Convert,args,out) == FVM_OK && v->elements.size() == 1 && v->elements[0].number == 13);
    }
    CHECK(call(clip,Remove,args,out) == FVM_OK && v->elements.empty());
    return true;
}


/* [GC:] EN: Use both root orders on one Stage and one receiver per type.
 * RU: Два порядка корня на одной Stage и один получатель на тип. */
bool run(FVM_Context *context, unsigned char recent, bool modern_root, FVM_AVM2ApiProfile profile)
{
    const Bytes main = film(modern_root ? recent : 29);
    const Bytes other = film(modern_root ? 29 : recent);
    FVM_Object *root = 0, *child = 0;
    CHECK(fvm_context_set_avm2_api_profile(context,profile) == FVM_OK &&
        fvm_load_memory(context,&main[0],main.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context,&root) == FVM_OK &&
        fvm_movieclip_advance(context,root,1) == FVM_OK &&
        fvm_movieclip_load_swf(context,&other[0],other.size(),"edit",&child) == FVM_OK);
    FVM_ObjectRootScope retained(context,child);
    CHECK(fvm_movieclip_advance(context,child,1) == FVM_OK);
    FVM_Object *modern = modern_root ? root : child;
    FVM_Object *old = modern_root ? child : root;
    const bool allowed = profile != FVM_AVM2_API_FP18;
    FVM_Value array;
    CHECK(call(old,Make,0,array) == FVM_OK && array.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope held(context,array.object);
    CHECK(visibility(old,array,false) && visibility(modern,array,allowed));
    CHECK(!allowed || sparse(modern,array));
    const Type types[] = {VectorIntType,VectorUIntType,VectorNumberType,VectorStringType,
        VectorAnyType,VectorObjectType,VectorNestedIntType};
    for (size_t i = 0; i < sizeof(types)/sizeof(types[0]); ++i)
    {
        FVM_Value receiver;
        CHECK(new_vector(context,types[i],0,false,receiver) == FVM_OK);
        FVM_ObjectRootScope root_scope(context,receiver.object);
        CHECK(visibility(old,receiver,false) && visibility(modern,receiver,allowed));
        CHECK(!allowed || typed(modern,receiver,types[i]));
    }
    return true;
}


/* EN: Demand native entries without fallback when JIT is available.
 * RU: При доступном JIT требовать нативных входов без отката. */
bool engine(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char versions[] = {30};
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP18,FVM_AVM2_API_FP19};
    for (size_t v = 0; v < sizeof(versions); ++v)
    {
        for (size_t p = 0; p < sizeof(profiles)/sizeof(profiles[0]); ++p)
        {
            for (unsigned int order = 0; order < 2; ++order)
            {
                FVM_Context *context = 0;
                FVM_ExecutionStats stats;
                stats.struct_size = sizeof(stats);
                bool ok = fvm_context_create(runtime,&context) == FVM_OK &&
                    fvm_execution_set_mode(context,mode,0) == FVM_OK &&
                    fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                    run(context,versions[v],order != 0,profiles[p]) &&
                    fvm_execution_get_stats(context,&stats) == FVM_OK &&
                    (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                        stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
                fvm_context_destroy(context);
                if (!ok)
                {
                    std::fprintf(stderr,"SWF%u order=%u profile=%d mode=%d\n",
                        unsigned(versions[v]),order,profiles[p],mode);
                    return false;
                }
            }
        }
    }
    return true;
}
}


/* EN: Run both execution modes. / RU: Запустить оба режима исполнения. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK &&
        engine(runtime,FVM_EXECUTION_INTERPRETER) && engine(runtime,FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("Array and Vector FP19 insertAt/removeAt, 12 mixed-domain cases PASS (JIT %d)\n",fvm_jit_available());
    }
    return ok ? 0 : 1;
}
