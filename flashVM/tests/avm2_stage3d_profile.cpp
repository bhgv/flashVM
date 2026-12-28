/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original mixed-domain ABC tests for FP11.4 Stage3D profile
 * negotiation, read-only constants, queued recreation and bounded presentation.
 * RU: Собственные ABC-тесты смешанных доменов: профили FP11.4, константы,
 * очередь пересоздания и ограниченный вывод.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/stage3d_private.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/capi/graphics_device_internal.h"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "Stage3D profile:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;


enum Closure
{
    Resolve = 1, /* Return the class / Вернуть класс. */
    Read, /* Read borrowed constant / Читать константу. */
    Baseline, /* Read baseline constant / Читать baseline. */
    Has, /* Own-property check / Проверка свойства. */
    In, /* in operator / Оператор in. */
    Write, /* Rejected assignment / Отказ записи. */
    Request, /* Explicit profile / Явный профиль. */
    DefaultRequest, /* Historical no-arg request / Запрос без аргументов. */
    BoundLength, /* Method length / Длина метода. */
    Configure, /* Configure back buffer / Настроить backbuffer. */
    Dispose, /* Dispose / Удалить. */
    Present, /* Present / Вывести. */
    MoveX, /* Move plane / Смещение плоскости. */
    Listener, /* Trace event type / Trace типа события. */
    End /* Method count / Число методов. */
};


/* EN: Assemble eager script closures from readable ABC instruction recipes.
 * RU: Собрать замыкания сценария из читаемых рецептов инструкций ABC. */
Bytes film(unsigned char version)
{
    const char *names[] = {"flash.display3D", "Context3DProfile", "BASELINE_CONSTRAINED",
        "BASELINE", "hasOwnProperty", "requestContext3D", "configureBackBuffer", "dispose",
        "present", "length", "x", "trace", "type", "resolve", "read", "base", "has",
        "inProfile", "write", "request", "defaultRequest", "boundLength", "configure",
        "disposeContext", "presentContext", "move", "listener", "flash.utils",
        "getDefinitionByName", "flash.display3D::Context3DProfile"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0, sizeof(names)/sizeof(names[0])+1};
    Bytes abc(prefix, prefix+sizeof(prefix));
    for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
    {
        avm2_test::string(abc, names[i]);
    }
    const unsigned char ns[] = {4,0x16,0,0x16,1,0x16,28,0,28};
    abc.insert(abc.end(), ns, ns+sizeof(ns));
    for (unsigned char i = 1; i < 27; ++i)
    {
        abc.push_back(7);
        abc.push_back(1);
        abc.push_back(i+1);
    }
    const unsigned char resolve_name[] = {7,3,29};
    abc.insert(abc.end(),resolve_name,resolve_name+sizeof(resolve_name));
    abc.push_back(End);
    const unsigned char counts[] = {0,0,1,1,1,1,2,3,1,1,3,2,1,2,1};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(), counts[i]+3, 0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(), script, script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        abc.push_back(12+i);
        abc.push_back(0);
        abc.push_back(i);
        abc.push_back(0);
        abc.push_back(0);
    }
    abc.push_back(End);
    Bytes init;
    init.push_back(0xd0);
    init.push_back(0x30);
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char closure[] = {0xd0,0x40,i,0x6d,i};
        init.insert(init.end(),closure,closure+sizeof(closure));
    }
    init.push_back(0x47);
    avm2_test::body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char resolve[] = {0x5d,27,0x2c,30,0x46,27,1,0x48}; // Dynamic lookup, including old domain.
    const unsigned char read[] = {0xd1,0x66,2,0x48}; // borrowed class.BASELINE_CONSTRAINED.
    const unsigned char base[] = {0xd1,0x66,3,0x48};
    const unsigned char has[] = {0xd1,0x2c,3,0x46,4,1,0x48};
    const unsigned char in[] = {0x2c,3,0xd1,0xb4,0x48};
    const unsigned char write[] = {0xd1,0xd2,0x61,2,0x47};
    const unsigned char request[] = {0xd1,0xd2,0xd3,0x4f,5,2,0x47};
    const unsigned char default_request[] = {0xd1,0x4f,5,0,0x47};
    const unsigned char length[] = {0xd1,0x66,5,0x66,9,0x48};
    const unsigned char configure[] = {0xd1,0xd2,0xd3,0x24,0,0x4f,6,3,0x47};
    const unsigned char dispose[] = {0xd1,0xd2,0x4f,7,1,0x47};
    const unsigned char present[] = {0xd1,0x4f,8,0,0x47};
    const unsigned char move[] = {0xd1,0xd2,0x61,10,0x47};
    const unsigned char listener[] = {0x5d,11,0xd1,0x66,12,0x4f,11,1,0x47};
    const unsigned char *code[] = {resolve,read,base,has,in,write,request,default_request,
        length,configure,dispose,present,move,listener};
    const size_t sizes[] = {sizeof(resolve),sizeof(read),sizeof(base),sizeof(has),sizeof(in),
        sizeof(write),sizeof(request),sizeof(default_request),sizeof(length),sizeof(configure),
        sizeof(dispose),sizeof(present),sizeof(move),sizeof(listener)};
    for (unsigned char i = 1; i < End; ++i)
    {
        avm2_test::body(abc,i,5,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return avm2_test::movie(abc,0,false,version);
}


/* [GC:] EN: Resolve the real guest closure in clip's declaring domain.
 * RU: Разрешить настоящее гостевое замыкание в домене объявления clip. */
FVM_AVM2Movie *plan(FVM_Object *clip)
{
    return fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
}


/* [GC:] EN: Invoke a rooted guest closure in its own version/profile.
 * RU: Вызвать удерживаемое замыкание в собственной версии/профиле. */
FVM_Result call(FVM_Object *clip, Closure method, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *movie = plan(clip);
    if (!movie || movie->entries.size() != 1 || movie->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value callback = movie->entries[0].state.values[method], receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,callback.object,receiver,count,args,1024*1024,0,work,out);
}


/* EN: Check guest rejection and clear pending exception before continuing.
 * RU: Проверить отказ гостя и очистить исключение перед продолжением. */
bool rejected(FVM_Context *context, FVM_Result result)
{
    return result == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK;
}


/* [GC:] EN: Compare static resolution and borrowed class access across domains.
 * RU: Сравнить статическое разрешение и заимствованный класс между доменами. */
bool reflection(FVM_Object *modern, FVM_Object *old, bool allowed)
{
    FVM_Value klass, out, args[2];
    FVM_Context *context = modern->owner;
    CHECK(rejected(context,call(old,Resolve,0,0,out)));
    if (!allowed)
    {
        CHECK(rejected(context,call(modern,Resolve,0,0,out)));
        return true;
    }
    CHECK(call(modern,Resolve,0,0,klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope root(context,klass.object);
    args[0] = klass;
    CHECK(call(modern,Read,1,args,out) == FVM_OK && load_name(out,"baselineConstrained"));
    CHECK(call(modern,Baseline,1,args,out) == FVM_OK && load_name(out,"baseline"));
    CHECK(call(modern,Has,1,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && out.boolean);
    CHECK(call(modern,In,1,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && out.boolean);
    fvm_value_string(&args[1],"bad");
    CHECK(rejected(context,call(modern,Write,2,args,out)));
    CHECK(rejected(context,call(old,Read,1,args,out)));
    CHECK(call(old,In,1,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
    CHECK(call(old,Has,1,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
    CHECK(call(modern,Read,1,args,out) == FVM_OK && load_name(out,"baselineConstrained"));
    return true;
}


/* EN: Verify queued profile choices on the actual device lease.
 * RU: Проверить выбор профилей очереди в настоящей записи устройства. */
FVM_Object *owner(FVM_Object *plane, bool constrained)
{
    FVM_Object *handle = load_object(plane,PlaneContext);
    Stage3DDeviceLease *lease = handle ? context3d_live_lease(*handle) : 0;
    return lease && lease->device && lease->constrained == constrained &&
        bool(lease->device->constrained_profile) == constrained ? handle : 0;
}


/* [GC:] EN: Register an ABC trace listener on a Stage3D plane.
 * RU: Зарегистрировать ABC-слушатель trace на плоскости Stage3D. */
bool listen(FVM_Object *clip, FVM_Object *plane, const char *type)
{
    FVM_Object *table = 0;
    CHECK(event_table(*plane,true,table) == FVM_OK);
    FVM_Value args[2], method, out;
    fvm_value_string(&args[0],type);
    args[1] = plan(clip)->entries[0].state.values[Listener];
    fvm_value_string(&method,"addEventListener");
    CHECK(loader_listeners(*plane,table,method,2,args,out) == FVM_OK);
    return true;
}


/* EN: Count true guest context creation and failure notifications.
 * RU: Подсчитать настоящие гостевые события создания и отказа. */
struct Events
{
    unsigned int created; /* context3DCreate / Создано. */
    unsigned int failed; /* error / Отказ. */
};


/* EN: Observe caller's event trace; no guest reentry.
 * RU: Получить trace события вызывающего без повторного входа. */
FVM_Result observed(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *args,
    FVM_Value *, void *data)
{
    Events &events = *static_cast<Events *>(data);
    if (argc != 1)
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


/* [GC:] EN: Validate Stage bounds and failed operations preserving the live
 * context; resize host then recover within the smaller extent.
 * RU: Проверить границы Stage и сохранение контекста при отказе;
 * уменьшить область хоста, затем восстановиться в новых границах. */
bool bounds(FVM_Object *clip, FVM_Object *plane, FVM_Object *handle)
{
    FVM_Context *context = clip->owner;
    FVM_Value args[3], out;
    args[0] = fvm_movieclip_storage::object(handle);
    fvm_value_number(&args[1],32);
    fvm_value_number(&args[2],24);
    CHECK(call(clip,Configure,3,args,out) == FVM_OK);
    fvm_value_number(&args[1],65);
    CHECK(rejected(context,call(clip,Configure,3,args,out)));
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_device_info(context3d_live(*handle),&info) == FVM_OK && info.width == 32 && info.height == 24);
    args[0] = fvm_movieclip_storage::object(plane);
    fvm_value_number(&args[1],32);
    CHECK(call(clip,MoveX,2,args,out) == FVM_OK);
    fvm_value_number(&args[1],33);
    CHECK(rejected(context,call(clip,MoveX,2,args,out)) && load_slot(plane,PlaneX).number == 32);
    CHECK(fvm_stage_set_viewport(context,48,48) == FVM_OK);
    args[0] = fvm_movieclip_storage::object(handle);
    CHECK(rejected(context,call(clip,Present,1,args,out)));
    args[0] = fvm_movieclip_storage::object(plane);
    fvm_value_number(&args[1],0);
    CHECK(call(clip,MoveX,2,args,out) == FVM_OK);
    args[0] = fvm_movieclip_storage::object(handle);
    CHECK(call(clip,Present,1,args,out) == FVM_OK);
    return true;
}


/* [GC:] EN: Request two profiles before poll, change generation in FIFO
 * order, preserve requested profile on disposal and host loss.
 * RU: Запросить два профиля до опроса, сменить поколения по FIFO,
 * сохранить профиль при dispose и потере хоста. */
bool lifecycle(FVM_Object *modern, FVM_Object *old, FVM_Object *p0, FVM_Object *p1, bool allowed)
{
    FVM_Context *context = modern->owner;
    FVM_Value args[3], out;
    args[0] = fvm_movieclip_storage::object(p0);
    fvm_value_string(&args[1],"auto");
    fvm_value_string(&args[2],"baselineConstrained");
    CHECK(rejected(context,call(old,Request,3,args,out)));
    CHECK(call(old,BoundLength,1,args,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 1);
    CHECK(call(modern,BoundLength,1,args,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == (allowed ? 2 : 1));
    if (!allowed)
    {
        CHECK(rejected(context,call(modern,Request,3,args,out)));
        CHECK(call(old,DefaultRequest,1,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK && owner(p0,false));
        return true;
    }
    Events events = {0,0};
    CHECK(fvm_avm1_set_trace_rooted(context,observed,&events,0) == FVM_OK);
    CHECK(listen(modern,p0,"context3DCreate") && listen(modern,p1,"context3DCreate") && listen(modern,p1,"error"));
    fvm_value_string(&args[2],"notAProfile");
    CHECK(rejected(context,call(modern,Request,3,args,out)));
    fvm_value_string(&args[2],"baselineConstrained");
    CHECK(call(old,DefaultRequest,1,args,out) == FVM_OK && call(modern,Request,3,args,out) == FVM_OK);
    CHECK(!load_object(p0,PlaneContext));
    CHECK(fvm_stage_prepare_render(context) == FVM_OK && owner(p0,false) && events.created == 1);
    FVM_Object *baseline = owner(p0,false);
    FVM_ObjectRootScope baseline_root(context,baseline);
    CHECK(fvm_stage_prepare_render(context) == FVM_OK && owner(p0,true) && events.created == 2);
    FVM_Object *constrained = owner(p0,true);
    FVM_ObjectRootScope constrained_root(context,constrained);
    CHECK(constrained != baseline && !context3d_live(*baseline));
    CHECK(bounds(modern,p0,constrained));
    args[0] = fvm_movieclip_storage::object(p1);
    CHECK(call(modern,Request,3,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    CHECK(!load_object(p1,PlaneContext) && events.failed == 1 && owner(p0,true) == constrained);
    CHECK(fvm_stage3d_lose(context,0) == FVM_OK && !context3d_live(*constrained));
    CHECK(fvm_stage_prepare_render(context) == FVM_OK && owner(p0,true) && events.created == 3);
    FVM_Object *restored = owner(p0,true);
    FVM_ObjectRootScope restored_root(context,restored);
    args[0] = fvm_movieclip_storage::object(restored);
    fvm_value_boolean(&args[1],true);
    CHECK(call(modern,Dispose,2,args,out) == FVM_OK && !context3d_live(*restored));
    CHECK(fvm_stage_prepare_render(context) == FVM_OK && owner(p0,true) && events.created == 4);
    args[0] = fvm_movieclip_storage::object(owner(p0,true));
    fvm_value_boolean(&args[1],false);
    CHECK(call(modern,Dispose,2,args,out) == FVM_OK && !load_object(p0,PlaneContext));
    args[0] = fvm_movieclip_storage::object(p1);
    fvm_value_string(&args[1],"software");
    fvm_value_string(&args[2],"baselineConstrained");
    CHECK(call(modern,Request,3,args,out) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK &&
        owner(p1,true) && events.created == 5 && events.failed == 1);
    CHECK(fvm_avm1_set_trace_rooted(context,0,0,0) == FVM_OK);
    return true;
}


/* [GC:] EN: Install one root and one child movie, then exercise shared Stage
 * from both declared versions under AUTO and capped profile selection.
 * RU: Установить корневой и дочерний фильмы, проверить общий Stage из обеих
 * версий при AUTO и ограничении профиля хостом. */
bool run(FVM_Context *context, unsigned char root_version, FVM_AVM2ApiProfile selection)
{
    Bytes root_image = film(root_version);
    Bytes child_image = film(root_version == 17 ? 16 : 17);
    FVM_Object *root = 0, *child = 0;
    CHECK(fvm_context_set_avm2_api_profile(context,selection) == FVM_OK);
    CHECK(fvm_load_memory(context,&root_image[0],root_image.size()) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK && fvm_swf_root(context,&root) == FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1) == FVM_OK);
    CHECK(fvm_movieclip_load_swf(context,&child_image[0],child_image.size(),"profile",&child) == FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1) == FVM_OK);
    FVM_Object *modern = root_version == 17 ? root : child;
    FVM_Object *old = root_version == 17 ? child : root;
    const bool allowed = selection != FVM_AVM2_API_FP11_3;
    CHECK(reflection(modern,old,allowed));
    FVM_Value planes;
    // The tiny ABC fixture has a zero RECT; use host logical viewport dimensions.
    // У малого ABC нулевой RECT; берём логический размер области хоста.
    context->stage_scale_mode = FVM_STAGE_NO_SCALE;
    CHECK(fvm_stage_set_viewport(context,64,48) == FVM_OK);
    CHECK(fvm_stage3d_configure(context,2,0) == FVM_OK);
    FVM_Object *stage = 0;
    CHECK(main_stage(context,true,stage) == FVM_OK && read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *p0 = load_object(stage,Stage3DPlaneSlot), *p1 = load_object(stage,Stage3DPlaneSlot+1);
    CHECK(p0 && p1 && lifecycle(modern,old,p0,p1,allowed));
    return true;
}


/* EN: Execute the full matrix in both engines, require native JIT entries.
 * RU: Выполнить матрицу обоих движков, требовать нативных входов JIT. */
bool engine(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const FVM_AVM2ApiProfile selections[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_3,FVM_AVM2_API_FP11_4};
    for (size_t i = 0; i < sizeof(selections)/sizeof(selections[0]); ++i)
    {
        for (unsigned char version = 16; version <= 17; ++version)
        {
            FVM_Context *context = 0;
            FVM_ExecutionStats stats;
            stats.struct_size = sizeof(stats);
            const bool ok = fvm_context_create(runtime,&context) == FVM_OK &&
                fvm_execution_set_mode(context,mode,0) == FVM_OK &&
                fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                run(context,version,selections[i]) && fvm_execution_get_stats(context,&stats) == FVM_OK &&
                (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                    stats.interpreter_entries && !stats.native_entries);
            fvm_context_destroy(context);
            if (!ok)
            {
                std::fprintf(stderr,"engine=%d root=%u selection=%d\n",mode,unsigned(version),selections[i]);
                return false;
            }
        }
    }
    return true;
}
}


/* EN: Run isolated interpreted and JIT-owned guest tests.
 * RU: Запустить изолированные гостевые проверки интерпретатора и JIT. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK &&
        engine(runtime,FVM_EXECUTION_INTERPRETER) && (!fvm_jit_available() || engine(runtime,FVM_EXECUTION_JIT));
    fvm_runtime_destroy(runtime);
    std::printf("Stage3D FP11.4 mixed-domain profile FIFO, bounds and recovery: %s (JIT %d)\n",ok ? "PASS" : "FAIL",fvm_jit_available() ? 1 : 0);
    return ok ? 0 : 1;
}
