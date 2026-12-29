/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify Stage scale changes through authored guest closures.
 * RU: Проверить смену масштаба Stage через собственные замыкания ABC.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/stage3d_private.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "AVM2 zoom:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

enum Method
{
    Basic = 1, /* Four arguments / Четыре аргумента. */
    Density,   /* Five arguments / Пять аргументов. */
    Browser,   /* Six arguments / Шесть аргументов. */
    Width,     /* Physical width / Физическая ширина. */
    Height,    /* Physical height / Физическая высота. */
    Scale,     /* Stage pixel ratio / Плотность пикселей. */
    Zoom,      /* Browser scale / Масштаб браузера. */
    Write,     /* Read-only rejection / Отказ записи. */
    Listener,  /* Trace event target zoom / Вывод масштаба цели. */
    Constant,  /* Event spelling / Имя события. */
    Own,       /* hasOwnProperty / Проверка свойства. */
    In,        /* Membership / Наличие. */
    EventOwn,  /* Static flag / Статическое свойство. */
    EventIn,   /* Static in / Наличие константы. */
    StageWrite, /* Read-only zoom / Запрет записи. */
    Memory,    /* Software GPU counter / Счётчик GPU. */
    MemoryWrite, /* Read-only counter / Запрет записи. */
    End        /* Closure count / Число замыканий. */
};
const unsigned char Counts[] = {0,5,6,7,1,1,1,1,1,1,0,2,2,0,0,1,1,1}; /* Formal counts / Число параметров. */


/* EN: Author each method in the declaring SWF. No source SDK is needed.
 * RU: Сформировать методы в объявляющем SWF без внешнего SDK. */
Bytes film(unsigned char version)
{
    using namespace avm2_test;
    const char *names[] = {"configureBackBuffer","configureBackBuffer","configureBackBuffer",
        "backBufferWidth","backBufferHeight","contentsScaleFactor","browserZoomFactor",
        "backBufferWidth","trace","BROWSER_ZOOM_CHANGE","hasOwnProperty","in","owns","contains","setter","totalGPUMemory","totalGPUMemory","target",
        "basic","density","browser","widthOf","heightOf","scaleOf","zoomOf",
        "tryWrite","listener","constant","own","member","eventOwn","eventMember","stageWrite","memory","tryMemory","flash.events","Event"};
    const unsigned char klass = sizeof(names)/sizeof(*names);
    const unsigned char prefix[] = {16,0,46,0,0,0,0,klass+1};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (unsigned int i = 0; i < klass; ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char ns[] = {3,0x16,0,0x16,klass-1,0,klass+1};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i = 1; i <= klass; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == klass ? 2 : 1);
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
        const unsigned char trait[] = {static_cast<unsigned char>(End+i),0,i,0,0};
        abc.insert(abc.end(),trait,trait+sizeof(trait));
        const unsigned char closure[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),closure,closure+sizeof(closure));
    }
    init.push_back(0x47);
    abc.push_back(End);
    body(abc,0,2,1,0,1,&init[0],init.size());
    for (unsigned char i = Basic; i <= Browser; ++i)
    {
        Bytes code;
        for (unsigned char j = 1; j <= Counts[i]; ++j)
        {
            code.push_back(0x62);
            code.push_back(j);
        }
        code.push_back(0x4f);
        code.push_back(i);
        code.push_back(Counts[i]-1);
        code.push_back(0x47);
        body(abc,i,Counts[i],Counts[i]+1,1,1,&code[0],code.size());
    }
    for (unsigned char i = Width; i <= Zoom; ++i)
    {
        const unsigned char read[] = {0xd1,0x66,i,0x48};
        body(abc,i,1,2,1,1,read,sizeof(read));
    }
    const unsigned char write[] = {0xd1,0x24,1,0x61,Width,0x47};
    const unsigned char listener[] = {0x5d,Listener,0xd1,0x66,End,0x66,Zoom,0x4f,Listener,1,0x47};
    const unsigned char constant[] = {0x60,klass,0x66,Constant,0x48};
    body(abc,Write,2,2,1,1,write,sizeof(write));
    body(abc,Listener,2,2,1,1,listener,sizeof(listener));
    body(abc,Constant,1,1,1,1,constant,sizeof(constant));
    const unsigned char own[] = {0xd1,0xd2,0x46,Own,1,0x48};
    const unsigned char in[] = {0xd2,0xd1,0xb4,0x48};
    const unsigned char event_own[] = {0x60,klass,0x2c,Constant,0x46,Own,1,0x48};
    const unsigned char event_in[] = {0x2c,Constant,0x60,klass,0xb4,0x48};
    const unsigned char stage_write[] = {0xd1,0x24,1,0x61,Zoom,0x47};
    body(abc,Own,2,3,1,1,own,sizeof(own));
    body(abc,In,2,3,1,1,in,sizeof(in));
    body(abc,EventOwn,2,1,1,1,event_own,sizeof(event_own));
    body(abc,EventIn,2,1,1,1,event_in,sizeof(event_in));
    body(abc,StageWrite,2,2,1,1,stage_write,sizeof(stage_write));
    const unsigned char memory[] = {0xd1,0x66,Memory,0x48};
    const unsigned char overwrite[] = {0xd1,0x24,1,0x61,MemoryWrite,0x47};
    body(abc,Memory,1,2,1,1,memory,sizeof(memory));
    body(abc,MemoryWrite,2,2,1,1,overwrite,sizeof(overwrite));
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
bool fault(FVM_Context *context, FVM_Result result)
{
    return result == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK;
}


/* [GC:] EN: Read physical size using genuine getproperty.
 * RU: Прочитать физические размеры настоящим getproperty. */
bool size_is(FVM_Object *clip, FVM_Object *handle, unsigned int width, unsigned int height)
{
    FVM_Value arg = object(handle), out;
    return call(clip,Width,&arg,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == width &&
        call(clip,Height,&arg,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == height;
}


/* [GC:] EN: Reflection must match the declaring version of the caller.
 * RU: Рефлексия должна соответствовать версии вызывающего. */
bool has(FVM_Object *clip, FVM_Object *receiver, const char *name, bool expected)
{
    FVM_Value args[2], out;
    args[0] = object(receiver);
    fvm_value_string(&args[1],name);
    CHECK(call(clip,Own,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !!out.boolean == expected);
    CHECK(call(clip,In,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !!out.boolean == expected);
    return true;
}


struct Notice
{
    unsigned int count; /* Observed notifications / Число уведомлений. */
    double zoom;        /* Last guest value / Последнее значение. */
    unsigned int width; /* Width at notification / Ширина при уведомлении. */
};


/* [GC:] EN: The real listener sees the published scale and new pixels.
 * RU: Настоящий слушатель видит опубликованный масштаб и новые размеры. */
FVM_Result observed(FVM_Context *context, FVM_Object *, unsigned int argc, const FVM_Value *args,
    FVM_Value *, void *data)
{
    Notice &notice = *static_cast<Notice *>(data);
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    if (argc != 1 || (!load_name(args[0],"1") && !load_name(args[0],"2")) ||
        fvm_graphics_device_info(stage3d_device(context,0),&info) != FVM_OK ||
        fvm_stage_set_display_scale(context,1,1) != FVM_INVALID_ARGUMENT)
    {
        return FVM_ERROR;
    }
    ++notice.count;
    notice.zoom = load_name(args[0],"1") ? 1 : 2;
    notice.width = info.width;
    return FVM_OK;
}


/* [GC:] EN: Register the exact closure belonging to the modern caller.
 * RU: Зарегистрировать точное замыкание нового вызывающего. */
bool listen(FVM_Object *clip, FVM_Object *stage, Notice &notice)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    FVM_Object *table = 0;
    CHECK(plan && event_table(*stage,true,table) == FVM_OK);
    FVM_Value args[2], method, out;
    args[1] = plan->entries[0].state.values[Listener];
    CHECK(call(clip,Constant,0,args[0]) == FVM_OK && load_name(args[0],"browserZoomChange"));
    fvm_value_string(&method,"addEventListener");
    CHECK(loader_listeners(*stage,table,method,2,args,out) == FVM_OK);
    return fvm_avm1_set_trace_rooted(clip->owner,observed,&notice,0) == FVM_OK;
}


/* EN: A denser 4 by 3 logical layer must still cover precisely that rectangle.
 * RU: При большей плотности слой всё ещё занимает ровно 4 на 3 единицы. */
bool composite(FVM_Context *context)
{
    unsigned char pixels[10*8*4] = {};
    FVM_RasterSurface target = {pixels,10,8,40};
    const FVM_Affine view = {2,0,0,2,1,1};
    CHECK(fvm_stage3d_composite(context,&target,&view) == FVM_OK);
    for (unsigned int y = 0; y < 8; ++y)
    {
        for (unsigned int x = 0; x < 10; ++x)
        {
            const unsigned char expected = x >= 1 && x < 9 && y >= 1 && y < 7 ? 255 : 0;
            const unsigned char *p = pixels+(y*10+x)*4;
            CHECK(p[0] == expected && !p[1] && !p[2] && p[3] == expected);
        }
    }
    return true;
}


/* [GC:] EN: Exercise both profile boundaries, both root orders and an OOM
 * on the second plane after reserving the first.
 * RU: Проверить обе границы профиля, оба порядка корня и нехватку памяти
 * на втором слое после успешного резервирования первого. */
bool run(FVM_Context *context, unsigned char recent, bool modern_root, FVM_AVM2ApiProfile profile)
{
    const Bytes main = film(modern_root ? recent : 16);
    const Bytes other = film(modern_root ? 16 : recent);
    FVM_Object *root = 0, *child = 0, *stage = 0;
    CHECK(fvm_context_set_avm2_api_profile(context,profile) == FVM_OK &&
        fvm_stage_set_display_scale(context,0,1) == FVM_INVALID_ARGUMENT &&
        fvm_stage_set_display_scale(context,1,-1) == FVM_INVALID_ARGUMENT &&
        fvm_stage_set_display_scale(context,1.25,1.5) == FVM_OK &&
        fvm_load_memory(context,&main[0],main.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context,&root) == FVM_OK &&
        fvm_movieclip_advance(context,root,1) == FVM_OK &&
        fvm_movieclip_load_swf(context,&other[0],other.size(),"scale",&child) == FVM_OK);
    FVM_ObjectRootScope retained(context,child);
    CHECK(fvm_movieclip_advance(context,child,1) == FVM_OK &&
        fvm_stage3d_configure(context,2,0) == FVM_OK);
    FVM_Object *modern = modern_root ? root : child;
    FVM_Object *old = modern_root ? child : root;
    FVM_Value planes, args[7], out;
    CHECK(main_stage(context,true,stage) == FVM_OK && read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *first = load_object(stage,Stage3DPlaneSlot);
    FVM_Object *second = load_object(stage,Stage3DPlaneSlot+1);
    CHECK(first && second && stage3d_request(*first) == FVM_OK && stage3d_request(*second) == FVM_OK &&
        fvm_stage_prepare_render(context) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    FVM_Object *handle = load_object(first,PlaneContext);
    FVM_Object *large = load_object(second,PlaneContext);
    CHECK(handle && large);
    FVM_ObjectRootScope held(context,handle);
    const bool browser = recent >= 26 && (profile == FVM_AVM2_API_AUTO || profile >= FVM_AVM2_API_FP15);
    FVM_Value receiver = object(stage);
    args[0] = object(handle);
    args[1] = number(4);
    args[2] = number(3);
    args[3] = number(2);
    for (unsigned int i = 4; i < 7; ++i)
    {
        fvm_value_boolean(&args[i],true);
    }
    const bool memory = recent >= 32 && (profile == FVM_AVM2_API_AUTO || profile >= FVM_AVM2_API_FP21);
    CHECK(has(old,handle,"totalGPUMemory",false) && has(modern,handle,"totalGPUMemory",memory));
    CHECK(fault(context,call(old,Memory,args,out)));
    if (memory)
    {
        CHECK(call(modern,Memory,args,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 0);
        CHECK(fault(context,call(modern,MemoryWrite,args,out)));
    }
    else
    {
        CHECK(fault(context,call(modern,Memory,args,out)));
    }
    CHECK(has(old,stage,"contentsScaleFactor",false) && has(modern,stage,"contentsScaleFactor",true));
    CHECK(has(modern,stage,"browserZoomFactor",browser) && has(modern,handle,"backBufferWidth",browser));
    CHECK(call(modern,EventOwn,0,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !!out.boolean == browser);
    CHECK(call(modern,EventIn,0,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !!out.boolean == browser);
    CHECK(fault(context,call(old,Density,args,out)));
    CHECK(fault(context,call(old,Scale,&receiver,out)) &&
        fault(context,call(old,Width,args,out)));
    CHECK(fault(context,call(old,Constant,0,out)));
    CHECK(call(modern,Scale,&receiver,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 1.25);
    if (browser)
    {
        CHECK(fault(context,call(modern,StageWrite,&receiver,out)));
        CHECK(size_is(modern,handle,0,0) && fault(context,call(modern,Write,args,out)));
    }
    CHECK(call(old,Basic,args,out) == FVM_OK && call(modern,Density,args,out) == FVM_OK);
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    CHECK(fvm_stage3d_info(context,0,&info) == FVM_OK && info.width == 5 && info.height == 4);
    FVM_GraphicsMemory charges;
    charges.struct_size = sizeof(charges);
    CHECK(fvm_stage3d_memory(context,0,&charges) == FVM_OK && charges.used == info.used_bytes &&
        charges.surfaces == 160 && charges.used > charges.surfaces);
    CHECK(fvm_stage3d_memory(context,2,&charges) == FVM_INVALID_ARGUMENT && charges.used == info.used_bytes);
    CHECK(fvm_stage3d_memory(context,1,&charges) == FVM_OK && charges.used == 0);
    if (memory)
    {
        CHECK(call(modern,Memory,args,out) == FVM_OK && out.number == 0);
    }
    if (!browser)
    {
        CHECK(fault(context,call(modern,Browser,args,out)));
        CHECK(fault(context,call(modern,Width,args,out)) &&
            fault(context,call(modern,Zoom,&receiver,out)));
        CHECK(fault(context,call(modern,Constant,0,out)));
        return fvm_stage_set_display_scale(context,2,3) == FVM_OK &&
            fvm_stage3d_info(context,0,&info) == FVM_OK && info.width == 8 && info.height == 6;
    }
    CHECK(call(modern,Browser,args,out) == FVM_OK && size_is(modern,handle,8,6));
    CHECK(call(modern,Zoom,&receiver,out) == FVM_OK && out.number == 1.5);
    args[1] = number(4096);
    CHECK(fault(context,call(modern,Browser,args,out)) && size_is(modern,handle,8,6));
    Notice notice = {0,0,0};
    CHECK(listen(modern,stage,notice) && fvm_gc_collect(context,0) == FVM_OK);
    CHECK(fvm_stage_set_display_scale(context,1.5,1.5) == FVM_OK && !notice.count &&
        size_is(modern,handle,9,7));
    CHECK(fvm_stage_set_display_scale(context,1.5,2) == FVM_OK && notice.count == 1 &&
        notice.zoom == 2 && notice.width == 12 && size_is(modern,handle,12,9));
    args[0] = object(large);
    args[1] = args[2] = number(64);
    CHECK(call(modern,Browser,args,out) == FVM_OK && size_is(modern,large,192,192));
    FVM_GraphicsDevice *device = context3d_live(*handle);
    FVM_RasterColor red = {255,0,0,255};
    CHECK(fvm_graphics_device_clear(device,red) == FVM_OK && fvm_graphics_device_present(device) == FVM_OK &&
        composite(context));
    CHECK(fvm_stage_set_display_scale(context,1.5,2) == FVM_OK && notice.count == 1 && composite(context));
    CHECK(fvm_stage_set_display_scale(context,1,20) == FVM_OUT_OF_MEMORY && notice.count == 1 &&
        size_is(modern,handle,12,9) && size_is(modern,large,192,192) && composite(context));
    CHECK(fvm_stage_set_display_scale(context,1,100) == FVM_INVALID_ARGUMENT && notice.count == 1 &&
        call(modern,Zoom,&receiver,out) == FVM_OK && out.number == 2 && composite(context));
    CHECK(fvm_stage_set_display_scale(context,1,1) == FVM_OK && notice.count == 2 &&
        notice.width == 4 && size_is(modern,large,64,64));
    args[0] = object(handle);
    args[1] = number(4);
    args[2] = number(3);
    CHECK(call(old,Basic,args,out) == FVM_OK && fvm_stage_set_display_scale(context,2,2) == FVM_OK &&
        size_is(modern,handle,4,3) && size_is(modern,large,256,256) && notice.count == 3);
    CHECK(fvm_avm1_set_trace_rooted(context,0,0,0) == FVM_OK);
    CHECK(fvm_stage3d_lose(context,0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        fault(context,call(modern,Width,args,out)) && size_is(modern,load_object(first,PlaneContext),0,0));
    CHECK(fvm_stage3d_memory(context,0,&charges) == FVM_OK && charges.used == 0);
    CHECK(fvm_stage3d_memory(context,1,&charges) == FVM_OK && charges.used > 0);
    if (memory)
    {
        CHECK(fault(context,call(modern,Memory,args,out)));
        args[0] = object(load_object(first,PlaneContext));
        CHECK(call(modern,Memory,args,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 0);
    }
    return true;
}


/* EN: Demand native entries without fallback when JIT is available.
 * RU: При доступном JIT требовать нативных входов без отката. */
bool engine(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const unsigned char versions[] = {17,25,26,29,31,32,33};
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP14,FVM_AVM2_API_FP15,
        FVM_AVM2_API_FP20,FVM_AVM2_API_FP21,FVM_AVM2_API_FP22};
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


/* EN: Exercise scale publication on a single runtime. / RU: Проверить масштаб в одном runtime. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK &&
        engine(runtime,FVM_EXECUTION_INTERPRETER) && engine(runtime,FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("Stage3D HiDPI, browser zoom and GPU memory, 168 mixed-domain cases PASS (JIT %d)\n",fvm_jit_available());
    }
    return ok ? 0 : 1;
}
