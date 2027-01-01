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
#include "flashvm/air.h"
#include <cstdlib>
#include <cstring>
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

#include "avm2_stage3d_zoom_abc.inc"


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


/* [GC:] EN: Compare both maxima read by the declaring movie on a borrowed context.
 * RU: Сравнить оба предела, прочитанные вызывающим фильмом у данного контекста. */
bool maxima(FVM_Object *clip, FVM_Object *handle, unsigned int width, unsigned int height)
{
    FVM_Value arg = object(handle), out;
    return call(clip,MaxWidth,&arg,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == width &&
        call(clip,MaxHeight,&arg,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == height;
}


/* [GC:] EN: Require versioned visibility and atomic writes before configuration.
 * RU: Проверить видимость по версии и атомарную запись до настройки устройства. */
bool initial_limits(FVM_Object *clip, FVM_Object *handle, bool visible)
{
    FVM_Context *context = clip->owner;
    FVM_Value args[] = {object(handle), number(32)};
    FVM_Value out;
    CHECK(has(clip,handle,"maxBackBufferWidth",visible) && has(clip,handle,"maxBackBufferHeight",visible));
    if (!visible)
    {
        CHECK(fault(context,call(clip,MaxWidth,args,out)));
        CHECK(fault(context,call(clip,MaxHeight,args,out)));
        CHECK(fault(context,call(clip,SetMaxWidth,args,out)));
        CHECK(fault(context,call(clip,SetMaxHeight,args,out)));
        return true;
    }
    CHECK(maxima(clip,handle,4096,4096));
    CHECK(call(clip,SetMaxWidth,args,out) == FVM_OK);
    args[1] = number(31);
    CHECK(fault(context,call(clip,SetMaxWidth,args,out)));
    args[1] = number(4097);
    CHECK(fault(context,call(clip,SetMaxHeight,args,out)) && maxima(clip,handle,32,4096));
    args[1] = number(4096);
    return call(clip,SetMaxWidth,args,out) == FVM_OK && maxima(clip,handle,4096,4096);
}


/* [GC:] EN: Exercise independent axes and plane ownership after a 64 by 64
 * logical configuration at density 2 and zoom 2. Check both resizing paths.
 * RU: После настройки 64 на 64 при плотности 2 и масштабе 2 проверить обе
 * оси, независимость слоёв и оба способа изменения размера. */
bool scaled_limits(FVM_Object *clip, FVM_Object *small, FVM_Object *large)
{
    FVM_Context *context = clip->owner;
    FVM_Value args[] = {object(large), number(63), number(64), number(2), number(0), number(0), number(0)};
    FVM_Value out;
    for (unsigned int i = 4; i < 7; ++i)
    {
        fvm_value_boolean(&args[i],true);
    }
    CHECK(fault(context,call(clip,SetMaxWidth,args,out)) && maxima(clip,large,4096,4096));
    args[1] = number(80);
    CHECK(call(clip,SetMaxWidth,args,out) == FVM_OK);
    args[1] = number(96);
    CHECK(call(clip,SetMaxHeight,args,out) == FVM_OK && maxima(clip,large,80,96));
    CHECK(maxima(clip,small,4096,4096) && size_is(clip,large,256,256));
    args[1] = number(81);
    CHECK(fault(context,call(clip,Browser,args,out)) && size_is(clip,large,256,256));
    args[1] = number(64);
    CHECK(call(clip,Browser,args,out) == FVM_OK && size_is(clip,large,80,96));
    CHECK(fvm_stage_set_display_scale(context,1,1.375) == FVM_OK && size_is(clip,large,80,88));
    CHECK(fvm_stage_set_display_scale(context,1,100) == FVM_OK && size_is(clip,large,80,96));
    CHECK(fvm_stage_set_display_scale(context,1,1) == FVM_OK && size_is(clip,large,64,64));
    args[0] = object(small);
    args[1] = number(4);
    CHECK(call(clip,SetMaxWidth,args,out) == FVM_OK);
    args[1] = number(3);
    return call(clip,SetMaxHeight,args,out) == FVM_OK && maxima(clip,small,4,3);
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
    const FVM_AIRProfile air = recent == 44 ? FVM_AIR_33_1 : recent == 50 ? FVM_AIR_50 : FVM_AIR_51;
    CHECK(fvm_context_set_avm2_api_profile(context,profile) == FVM_OK &&
        fvm_stage_set_display_scale(context,0,1) == FVM_INVALID_ARGUMENT &&
        fvm_stage_set_display_scale(context,1,-1) == FVM_INVALID_ARGUMENT &&
        fvm_stage_set_display_scale(context,1.25,1.5) == FVM_OK &&
        (recent > 43 ? fvm_air_load_memory(context,air,&main[0],main.size()) :
            fvm_load_memory(context,&main[0],main.size())) == FVM_OK &&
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
    CHECK(initial_limits(old,handle,false) && initial_limits(modern,handle,browser));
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
    CHECK(scaled_limits(modern,handle,large));
    CHECK(fvm_stage3d_lose(context,0) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        fault(context,call(modern,Width,args,out)) && size_is(modern,load_object(first,PlaneContext),0,0));
    CHECK(fault(context,call(modern,MaxWidth,args,out)) && fault(context,call(modern,SetMaxHeight,args,out)) &&
        maxima(modern,load_object(first,PlaneContext),4096,4096) && maxima(modern,large,80,96));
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


/* EN: Test each API ceiling and both domain orders for a selected Player version.
 * AIR uses the host application as root. Require actual native entries when available.
 * RU: Проверить каждый профиль и оба порядка доменов для версии Player.
 * У AIR корнем служит приложение. При доступном JIT требовать нативных входов. */
bool engine(FVM_Runtime *runtime, FVM_ExecutionMode mode, unsigned char version)
{
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP14,FVM_AVM2_API_FP15,
        FVM_AVM2_API_FP20,FVM_AVM2_API_FP21,FVM_AVM2_API_FP22};
    for (size_t p = 0; p < sizeof(profiles)/sizeof(profiles[0]); ++p)
    {
        for (unsigned int order = version > 43 ? 1U : 0U; order < 2; ++order)
        {
            FVM_Context *context = 0;
            FVM_ExecutionStats stats;
            stats.struct_size = sizeof(stats);
            bool ok = fvm_context_create(runtime,&context) == FVM_OK &&
                fvm_execution_set_mode(context,mode,0) == FVM_OK &&
                fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                run(context,version,order != 0,profiles[p]) &&
                fvm_execution_get_stats(context,&stats) == FVM_OK &&
                (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                    stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
            fvm_context_destroy(context);
            if (!ok)
            {
                std::fprintf(stderr,"SWF%u order=%u profile=%d mode=%d\n",
                    unsigned(version),order,profiles[p],mode);
                return false;
            }
        }
    }
    return true;
}
}


/* EN: Run all versions by default. CTest selects a single SWF per time budget.
 * RU: По умолчанию пройти все версии. CTest выделяет время каждой SWF отдельно. */
int main()
{
    const char *selected = std::getenv("FVM_TEST_STAGE3D_SWF");
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK;
    unsigned int cases = 0;
    for (unsigned char version = 17; ok && version <= 51; ++version)
    {
        if (version > 44 && version < 50)
        {
            continue;
        }
        char label[16];
        std::sprintf(label,"%u",unsigned(version));
        if (selected && std::strcmp(selected,label))
        {
            continue;
        }
        ok = engine(runtime,FVM_EXECUTION_INTERPRETER,version) && engine(runtime,FVM_EXECUTION_JIT,version);
        cases += version > 43 ? 12U : 24U;
    }
    fvm_runtime_destroy(runtime);
    if (!ok || !cases)
    {
        std::fprintf(stderr,"Stage3D scale checks failed for SWF %s\n",selected ? selected : "matrix");
        return 1;
    }
    std::printf("Stage3D HiDPI, limits, zoom and memory, %u mixed-domain cases PASS (JIT %d)\n",
        cases,fvm_jit_available());
    return 0;
}
