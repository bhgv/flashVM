/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF20–25 profile metadata, matching and no-GPU failure tests.
 * RU: Авторские проверки профилей SWF20–25, согласования и отказа без GPU.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/stage3d_requests.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Stage3D matching:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;

enum Closure
{
    Resolve = 1, /* Context3DProfile class / Класс. */
    Extended,    /* Constant / Константа. */
    Profile,     /* Getter / Свойство. */
    Has,         /* Named reflection / Рефлексия. */
    In,          /* Membership / Наличие. */
    Request,     /* Two-argument direct request / Запрос. */
    Match,       /* Typed vector matching / Согласование. */
    NoArg,       /* Wrong arity / Неверная арность. */
    Length,      /* Bound method length / Длина. */
    Write,       /* Read-only profile write / Запись профиля. */
    Listener,    /* Actual event callback / Обработчик. */
    Standard,    /* FP14 constant / Константа FP14. */
    End          /* Count / Число. */
};


/* EN: Author fixed guest entry points and dynamic membership on the real SWF version.
 * RU: Авторские гостевые входы и динамическое наличие в реальной версии SWF. */
Bytes film(unsigned char version)
{
    const char *names[] = {"flash.display3D","Context3DProfile","BASELINE_EXTENDED","profile",
        "hasOwnProperty","requestContext3D","requestContext3DMatchingProfiles","length","trace","type",
        "resolve","extended","readProfile","has","inMember","request","match","noArg","lengthOf","write","listener","standardConstant","STANDARD"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,24};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i = 0; i < sizeof(names)/sizeof(*names); ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char namespaces[] = {3,0x16,0,0x16,1,0,24};
    abc.insert(abc.end(),namespaces,namespaces+sizeof(namespaces));
    for (unsigned char i = 1; i < 24; ++i)
    {
        const unsigned char name[] = {7,static_cast<unsigned char>(i == 2 ? 2 : 1),i};
        abc.insert(abc.end(),name,name+sizeof(name));
    }
    abc.push_back(End);
    const unsigned char counts[] = {0,0,1,1,2,2,3,2,1,1,2,1,1};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(10+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
    }
    abc.push_back(End);
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char code[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),code,code+sizeof(code));
    }
    init.push_back(0x47);
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char resolve[] = {0x60,2,0x48};
    const unsigned char extended[] = {0xd1,0x66,3,0x48};
    const unsigned char profile[] = {0xd1,0x66,4,0x48};
    const unsigned char has[] = {0xd1,0xd2,0x46,5,1,0x48};
    const unsigned char in[] = {0xd2,0xd1,0xb4,0x48};
    const unsigned char request[] = {0xd1,0xd2,0xd3,0x4f,6,2,0x47};
    const unsigned char match[] = {0xd1,0xd2,0x4f,7,1,0x47};
    const unsigned char noarg[] = {0xd1,0x4f,7,0,0x47};
    const unsigned char length[] = {0xd1,0x66,7,0x66,8,0x48};
    const unsigned char write[] = {0xd1,0xd2,0x61,4,0x47};
    const unsigned char listener[] = {0x5d,9,0xd1,0x66,10,0x4f,9,1,0x47};
    const unsigned char standard[] = {0xd1,0x66,23,0x48};
    const unsigned char *code[] = {resolve,extended,profile,has,in,request,match,noarg,length,write,listener,standard};
    const size_t sizes[] = {sizeof(resolve),sizeof(extended),sizeof(profile),sizeof(has),sizeof(in),sizeof(request),
        sizeof(match),sizeof(noarg),sizeof(length),sizeof(write),sizeof(listener),sizeof(standard)};
    for (unsigned char i = 1; i < End; ++i)
    {
        body(abc,i,4,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return movie(abc,0,false,version);
}


/* [GC:] EN: Retrieve the owning movie's verified ABC plan from clip.
 * RU: Получить проверенный ABC-план фильма clip. */
FVM_AVM2Movie *plan(FVM_Object *clip)
{
    return fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
}


/* [GC:] EN: Invoke the declared method on rooted arguments in its own plan.
 * RU: Вызвать объявленный метод с удерживаемыми аргументами в своём плане. */
FVM_Result call(FVM_Object *clip, Closure method, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *p = plan(clip);
    if (!p || p->entries.size() != 1 || p->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,p->entries[0].state.values[method].object,receiver,
        count,args,1024*1024,0,work,out);
}


/* EN: Reject a guest call and clear its exception; optionally check exact ID.
 * RU: Проверить отказ гостя и очистить исключение; при необходимости сверить ID. */
bool fault(FVM_Context *context, FVM_Result result, int expected = -1)
{
    FVM_Value exception,id;
    if (result != FVM_EXCEPTION)
    {
        fprintf(stderr,"unexpected status %d, expected exception ID %d\n",int(result),expected);
    }
    CHECK(result == FVM_EXCEPTION && fvm_exception_get(context,&exception) == FVM_OK);
    if (expected >= 0)
    {
        CHECK(fvm_object_get(context,exception.object,"errorID",&id) == FVM_OK &&
            id.type == FVM_VALUE_NUMBER && id.number == expected);
    }
    return fvm_exception_clear(context) == FVM_OK;
}


/* EN: Hidden native member lookup may report a missing/unsupported status.
 * RU: Скрытый нативный член может вернуть статус отсутствия/неподдержки. */
bool absent(FVM_Context *context, FVM_Result result)
{
    return result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED || fault(context,result);
}


/* EN: Examine hasOwnProperty and in using the supplied receiver and string.
 * RU: Проверить hasOwnProperty и in для получателя и строки. */
bool gate(FVM_Object *clip,const FVM_Value &receiver,const char *name,bool allowed)
{
    FVM_Value args[2],out;
    args[0] = receiver;
    fvm_value_string(&args[1],name);
    CHECK(call(clip,Has,2,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && bool(out.boolean) == allowed);
    CHECK(call(clip,In,2,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && bool(out.boolean) == allowed);
    return true;
}


/* [GC:] EN: Register an actual ABC callback for the named native event.
 * RU: Зарегистрировать настоящее ABC-замыкание для нативного события. */
bool listen(FVM_Object *clip,FVM_Object *plane,const char *type)
{
    FVM_Object *table = 0;
    CHECK(event_table(*plane,true,table) == FVM_OK);
    FVM_Value args[2],method,out;
    fvm_value_string(&args[0],type);
    args[1] = plan(clip)->entries[0].state.values[Listener];
    fvm_value_string(&method,"addEventListener");
    return loader_listeners(*plane,table,method,2,args,out) == FVM_OK;
}


struct Events
{
    unsigned int created; /* Successful publications / Успешные публикации. */
    unsigned int failed;  /* Asynchronous failures / Асинхронные отказы. */
};


/* EN: Count the guest's trace of actual delivered events; never reenter.
 * RU: Подсчитать trace доставленных событий без повторного входа. */
FVM_Result observed(FVM_Context *,FVM_Object *,unsigned int count,const FVM_Value *args,FVM_Value *,void *data)
{
    Events &events = *static_cast<Events *>(data);
    if (count != 1)
    {
        return FVM_ERROR;
    }
    if (load_name(args[0],"context3DCreate"))
    {
        ++events.created;
    }
    else if (load_name(args[0],"error"))
    {
        ++events.failed;
    }
    else
    {
        return FVM_ERROR;
    }
    return FVM_OK;
}


/* [GC:] EN: Validate mixed-domain feature gates and actual generation identity.
 * RU: Проверить допуски смешанных доменов и идентичность поколений. */
bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile selection)
{
    const Bytes main = film(modern_root ? recent : 20),sub = film(modern_root ? 20 : recent);
    FVM_Object *root = 0,*child = 0,*stage = 0;
    CHECK(fvm_context_set_avm2_api_profile(context,selection) == FVM_OK &&
        fvm_load_memory(context,&main[0],main.size()) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context,&root) == FVM_OK && fvm_movieclip_advance(context,root,1) == FVM_OK &&
        fvm_movieclip_load_swf(context,&sub[0],sub.size(),"profiles",&child) == FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1) == FVM_OK && fvm_stage3d_configure(context,2,0) == FVM_OK);
    FVM_Value planes;
    CHECK(main_stage(context,true,stage) == FVM_OK && read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *plane = load_object(stage,Stage3DPlaneSlot),*empty = load_object(stage,Stage3DPlaneSlot+1);
    CHECK(plane && empty);
    FVM_Object *modern = modern_root ? root : child,*old = modern_root ? child : root;
    const bool extended = selection != FVM_AVM2_API_FP11_7;
    const bool matched = recent >= 23 && (selection == FVM_AVM2_API_AUTO ||
        selection == FVM_AVM2_API_FP12 || selection == FVM_AVM2_API_FP13 || selection == FVM_AVM2_API_FP14);
    const bool standard = recent == 25 && (selection == FVM_AVM2_API_AUTO || selection == FVM_AVM2_API_FP14);
    FVM_Value klass,out,args[3];
    CHECK(call(modern,Resolve,0,0,klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope klass_root(context,klass.object);
    CHECK(gate(old,klass,"BASELINE_EXTENDED",false) &&
        gate(modern,klass,"BASELINE_EXTENDED",extended) && absent(context,call(old,Extended,1,&klass,out)));
    if (extended)
    {
        CHECK(call(modern,Extended,1,&klass,out) == FVM_OK && load_name(out,"baselineExtended"));
    }
    else
    {
        CHECK(absent(context,call(modern,Extended,1,&klass,out)));
    }
    CHECK(gate(old,klass,"STANDARD",false) &&
        gate(modern,klass,"STANDARD",standard) && absent(context,call(old,Standard,1,&klass,out)));
    if (standard)
    {
        CHECK(call(modern,Standard,1,&klass,out) == FVM_OK && load_name(out,"standard"));
    }
    else
    {
        CHECK(absent(context,call(modern,Standard,1,&klass,out)));
    }
    CHECK(gate(old,object(plane),"requestContext3DMatchingProfiles",false) &&
        gate(modern,object(plane),"requestContext3DMatchingProfiles",matched));
    Events events = {0,0};
    CHECK(fvm_avm1_set_trace_rooted(context,observed,&events,0) == FVM_OK &&
        listen(modern,plane,"context3DCreate") && listen(modern,plane,"error") && listen(modern,empty,"error"));
    CHECK(stage3d_request(*plane) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK && events.created == 1);
    FVM_Object *baseline = load_object(plane,PlaneContext);
    CHECK(baseline && context3d_live(*baseline));
    FVM_ObjectRootScope baseline_root(context,baseline);
    FVM_Value handle = object(baseline);
    CHECK(gate(old,handle,"profile",false) && gate(modern,handle,"profile",matched) &&
        absent(context,call(old,Profile,1,&handle,out)));
    if (matched)
    {
        CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"baseline"));
        args[0] = handle;
        fvm_value_string(&args[1],"baselineConstrained");
        CHECK(fault(context,call(modern,Write,2,args,out),1074));
    }
    else
    {
        CHECK(absent(context,call(modern,Profile,1,&handle,out)));
    }
    args[0] = object(plane);
    fvm_value_string(&args[1],"auto");
    fvm_value_string(&args[2],"standard");
    CHECK(fault(context,call(old,Request,3,args,out),2008) && requests(*plane).count == 0);
    if (!standard)
    {
        CHECK(fault(context,call(modern,Request,3,args,out),2008) && requests(*plane).count == 0);
    }
    fvm_value_string(&args[2],"baselineExtended");
    CHECK(fault(context,call(old,Request,3,args,out),2008));
    if (extended)
    {
        CHECK(call(modern,Request,3,args,out) == FVM_OK && !events.failed &&
            load_object(plane,PlaneContext) == baseline && fvm_stage_prepare_render(context) == FVM_OK &&
            events.failed == 1 && events.created == 1 && load_object(plane,PlaneContext) == baseline);
    }
    else
    {
        CHECK(fault(context,call(modern,Request,3,args,out),2008) && !events.failed);
    }
    FVM_Value vector;
    CHECK(new_vector(context,VectorStringType,2,false,vector) == FVM_OK);
    FVM_ObjectRootScope vector_root(context,vector.object);
    VectorValue *profiles = vector_value(context,vector);
    CHECK(profiles);
    fvm_value_string(&profiles->elements[0],"baselineExtended");
    fvm_value_string(&profiles->elements[1],"baseline");
    args[1] = vector;
    CHECK(absent(context,call(old,Match,2,args,out)));
    if (!matched)
    {
        CHECK(absent(context,call(modern,Match,2,args,out)));
        return fvm_avm1_set_trace_rooted(context,0,0,0) == FVM_OK;
    }
    CHECK(call(modern,Length,1,args,out) == FVM_OK && out.number == 1 &&
        fault(context,call(modern,NoArg,1,args,out),1063));
    fvm_value_string(&args[1],"baseline");
    CHECK(fault(context,call(modern,Match,2,args,out),1034));
    args[1] = vector;
    fvm_value_string(&profiles->elements[1],standard ? "standardConstrained" : "standard");
    CHECK(fault(context,call(modern,Match,2,args,out),2008) && requests(*plane).count == 0);
    profiles->elements.clear();
    CHECK(fault(context,call(modern,Match,2,args,out),2008) && requests(*plane).count == 0);
    profiles->elements.resize(2);
    fvm_value_string(&profiles->elements[0],"baselineConstrained");
    fvm_value_string(&profiles->elements[1],"baseline");
    args[0] = object(empty);
    CHECK(fault(context,call(modern,Match,2,args,out)) && requests(*empty).count == 0);
    CHECK(listen(modern,empty,"context3DCreate") && call(modern,Match,2,args,out) == FVM_OK &&
        requests(*empty).count == 1 && !load_object(empty,PlaneContext));
    // No software fallback even though baseline CPU exists. Snapshot is independent.
    // Нет подмены GPU программным baseline; снимок независим.
    fvm_value_string(&profiles->elements[0],"bad");
    CHECK(fvm_gc_collect(context,0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        events.failed == 2 && events.created == 1 && !load_object(empty,PlaneContext));
    fvm_value_string(&profiles->elements[0],"baselineExtended");
    args[0] = object(plane);
    CHECK(call(modern,Match,2,args,out) == FVM_OK &&
        fault(context,call(modern,Match,2,args,out)) && requests(*plane).count == 1);
    fvm_value_string(&args[1],"auto");
    fvm_value_string(&args[2],"baseline");
    CHECK(fault(context,call(modern,Request,3,args,out)) &&
        fvm_stage_prepare_render(context) == FVM_OK && events.failed == 3 &&
        load_object(plane,PlaneContext) == baseline && context3d_live(*baseline));
    fvm_value_string(&args[2],"baselineConstrained");
    CHECK(call(modern,Request,3,args,out) == FVM_OK);
    args[1] = vector;
    CHECK(fault(context,call(modern,Match,2,args,out)) &&
        fvm_stage_prepare_render(context) == FVM_OK && events.created == 2);
    FVM_Object *constrained = load_object(plane,PlaneContext);
    CHECK(constrained && constrained != baseline && !context3d_live(*baseline));
    handle = object(constrained);
    CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"baselineConstrained"));
    handle = object(baseline);
    CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"baseline"));
    CHECK(fvm_stage3d_lose(context,0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        events.created == 3 && load_object(plane,PlaneContext) != constrained);
    handle = object(load_object(plane,PlaneContext));
    CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"baselineConstrained"));
    const unsigned long budget = 96UL*1024UL*1024UL;
    CHECK(fvm_stage3d_configure_extended_reference(context,budget) == FVM_OK);
    args[0] = object(plane);
    fvm_value_string(&args[1],"software");
    fvm_value_string(&args[2],"baselineExtended");
    CHECK(call(modern,Request,3,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK && events.created == 4);
    FVM_Object *extended_handle = load_object(plane,PlaneContext);
    FVM_ObjectRootScope extended_root(context,extended_handle);
    CHECK(extended_handle && context3d_live_lease(*extended_handle)->extended);
    handle = object(extended_handle);
    CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"baselineExtended"));
    CHECK(call(modern,Request,3,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        events.created == 5 && load_object(plane,PlaneContext) == extended_handle);
    args[1] = vector;
    CHECK(call(modern,Match,2,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        events.failed == 4 && events.created == 5 && load_object(plane,PlaneContext) == extended_handle);
    CHECK(fvm_stage3d_configure_extended_reference(context,0) == FVM_OK && context3d_live(*extended_handle));
    fvm_value_string(&args[1],"auto");
    CHECK(call(modern,Request,3,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        events.failed == 5 && events.created == 5 && load_object(plane,PlaneContext) == extended_handle);
    CHECK(fvm_stage3d_configure_extended_reference(context,budget+1024UL) == FVM_OK &&
        call(modern,Request,3,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        events.created == 6 && !context3d_live(*extended_handle));
    handle = object(load_object(plane,PlaneContext));
    CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"baselineExtended"));
    if (standard)
    {
        FVM_Object *current = handle.object;
        FVM_ObjectRootScope current_root(context,current);
        const Events before = events;
        args[0] = object(plane);
        fvm_value_string(&args[2],"standard");
        const char *modes[] = {"auto","software"};
        for (size_t i = 0; i < 2; ++i)
        {
            fvm_value_string(&args[1],modes[i]);
            CHECK(call(modern,Request,3,args,out) == FVM_OK && requests(*plane).count == 1 &&
                fvm_stage_prepare_render(context) == FVM_OK && events.failed == before.failed + i + 1 &&
                events.created == before.created && load_object(plane,PlaneContext) == current && context3d_live(*current));
        }
        args[1] = vector;
        fvm_value_string(&profiles->elements[0],"standard");
        fvm_value_string(&profiles->elements[1],"baseline");
        CHECK(call(modern,Match,2,args,out) == FVM_OK && requests(*plane).count == 1);
        fvm_value_string(&profiles->elements[0],"baselineExtended");
        CHECK(fvm_gc_collect(context,0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            events.failed == before.failed + 3 && events.created == before.created &&
            load_object(plane,PlaneContext) == current && context3d_live(*current));
        CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"baselineExtended"));
        CHECK(fvm_stage3d_configure_standard_reference(context,budget) == FVM_OK);
        fvm_value_string(&profiles->elements[0],"standard");
        CHECK(call(modern,Match,2,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            events.failed == before.failed + 4 && events.created == before.created && context3d_live(*current));
        fvm_value_string(&args[1],"auto");
        fvm_value_string(&args[2],"standard");
        CHECK(call(modern,Request,3,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            events.created == before.created + 1 && !context3d_live(*current));
        handle = object(load_object(plane,PlaneContext));
        FVM_ObjectRootScope standard_root(context,handle.object);
        CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"standard"));
        CHECK(call(modern,Request,3,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            events.created == before.created + 2 && load_object(plane,PlaneContext) == handle.object);
        CHECK(call(modern,Request,3,args,out) == FVM_OK &&
            fvm_stage3d_configure_standard_reference(context,budget+1024UL) == FVM_OK &&
            fvm_stage_prepare_render(context) == FVM_OK && events.created == before.created + 3 &&
            !context3d_live(*handle.object));
        CHECK(fvm_stage3d_lose(context,0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
            events.created == before.created + 4 && events.failed == before.failed + 4);
        handle = object(load_object(plane,PlaneContext));
        CHECK(call(modern,Profile,1,&handle,out) == FVM_OK && load_name(out,"standard"));
    }
    return fvm_avm1_set_trace_rooted(context,0,0,0) == FVM_OK;
}
}


/* EN: Verify SWF21–25 with seven ceilings, two root orders and both engines.
 * RU: Проверить SWF21–25 с семью потолками, двумя порядками и обоими движками. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK) return 1;
    config.memory_limit_bytes = 128UL*1024UL*1024UL;
    if (fvm_runtime_create(&config,&runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_AVM2ApiProfile caps[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_7,FVM_AVM2_API_FP11_8,
        FVM_AVM2_API_FP11_9,FVM_AVM2_API_FP12,FVM_AVM2_API_FP13,FVM_AVM2_API_FP14};
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok = true;
    for (unsigned char v = 21; v <= 25; ++v)
    {
        for (size_t p = 0; p < sizeof(caps)/sizeof(*caps); ++p)
        {
            for (size_t m = 0; m < sizeof(modes)/sizeof(*modes); ++m)
            {
                for (unsigned int order = 0; order < 2; ++order)
                {
                    FVM_Context *context = 0;
                    FVM_ExecutionStats stats;
                    stats.struct_size = sizeof(stats);
                    const bool pass = fvm_context_create(runtime,&context) == FVM_OK &&
                        fvm_execution_set_mode(context,modes[m],0) == FVM_OK &&
                        fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                        run(context,v,order != 0,caps[p]) && fvm_gc_collect(context,0) == FVM_OK &&
                        fvm_execution_get_stats(context,&stats) == FVM_OK &&
                        (modes[m] == FVM_EXECUTION_JIT && fvm_jit_available() ?
                            stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
                    std::printf("Stage3D matching SWF%u profile=%d mode=%d modernRoot=%u %s\n",
                        v,caps[p],modes[m],order,pass ? "PASS" : "FAIL");
                    ok = pass && ok;
                    fvm_context_destroy(context);
                }
            }
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
