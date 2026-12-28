/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise guest-native ATF admission, owner render, GC and disposal without ASC.
 * RU: Проверить гостевой допуск ATF, render владельца, GC и dispose без ASC.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/stage3d_private.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/gc/common/weak_object.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/graphics_texture.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "thread_port.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "AVM2 ATF async:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;

/* EN: Framed 2x2 red legacy ATF at offset 2; then ETC1 with bad differential.
 * RU: Красный старый ATF 2x2 со смещением 2; затем ETC1 с неверной разностью. */
const unsigned char red[] = {99,88,'A','T','F',0,0,21,3,1,1,1,
    0,0,8,0,248,0,0,0,0,0,0,0,0,0,0,0,0, 0x55};
const unsigned char broken[] = {99,88,'A','T','F',0,0,21,3,1,1,1,
    0,0,0,0,0,0,0,0,8,4,0,0,2,0,0,0,0};


/* [GC:] EN: Invoke the same guest-native Stage3D dispatcher as ABC.
 * RU: Вызвать тот же гостевой диспетчер Stage3D, что и ABC. */
FVM_Result call(FVM_Object &receiver, GlobalNative id, const char *name,
    size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Value key;
    fvm_value_string(&key, name);
    FVM_ExecutionWorkScope work(receiver.owner);
    return call_stage3d(receiver, id, key, count, args, out, work);
}


/* [GC:] EN: Create one real compressed guest Texture.
 * RU: Создать настоящую гостевую compressed Texture. */
FVM_Result create(FVM_Object &owner, FVM_Value &out)
{
    FVM_Value args[4];
    fvm_value_number(&args[0], 2);
    fvm_value_number(&args[1], 2);
    fvm_value_string(&args[2], "compressed");
    fvm_value_boolean(&args[3], false);
    return call(owner, NativeContext3D, "createTexture", 4, args, out);
}


/* [GC:] EN: Submit using absolute offset two, optionally synchronously.
 * RU: Отправить со смещением два, при необходимости синхронно. */
FVM_Result upload(FVM_Object &texture, const FVM_Value &source, bool async)
{
    FVM_Value args[3], out;
    args[0] = source;
    fvm_value_number(&args[1], 2);
    fvm_value_boolean(&args[2], async);
    return call(texture, NativeTexture, "uploadCompressedTextureFromByteArray", 3, args, out);
}


/* EN: Check every channel of the live base level.
 * RU: Проверить каждый канал живого базового уровня. */
bool pixels(Stage3DDeviceLease &lease, FVM_GraphicsHandle token, bool loaded, unsigned int faces = 1)
{
    unsigned char rgba[16] = {};
    for (unsigned int face = 0; face < faces; ++face)
    {
        if (fvm_graphics_texture_read(lease.device, token, face, 0, rgba, sizeof(rgba)) != FVM_OK)
        {
            return false;
        }
        for (size_t i = 0; i < sizeof(rgba); i += 4)
        {
            if (rgba[i] != (loaded ? 255 : 0) || rgba[i+1] || rgba[i+2] ||
                rgba[i+3] != (loaded ? 255 : 0))
            {
                return false;
            }
        }
    }
    return true;
}


struct Events
{
    unsigned int ready; /* Successful publications / Успешные публикации. */
    unsigned int error; /* Deferred errors / Отложенные ошибки. */
    FVM_Object *owner; /* [GC:] Borrowed rooted owner / Удерживаемый владелец. */
    bool dispose; /* Retire context in callback / Удалить контекст из callback. */
    unsigned int faces; /* Face count for success / Число граней успеха. */
    FVM_GraphicsHandle success; /* Expected success token / Токен успеха. */
    FVM_GraphicsHandle failure; /* Expected failure token / Токен ошибки. */
    FVM_Value callback; /* [GC:] Rooted script closure / Удерживаемое замыкание. */

    Events() : ready(0), error(0), owner(0), dispose(false), faces(1), success(), failure(), callback()
    {
    }
};


/* [GC:] EN: The real ABC listener traces Event.type. Host verifies already
 * published pixels and can retire the device reentrantly before the callback returns.
 * RU: Настоящий ABC-слушатель выводит Event.type. Хост проверяет уже
 * опубликованные пиксели и может удалить устройство до возврата callback. */
FVM_Result observed(FVM_Context *, FVM_Object *, unsigned int argc,
    const FVM_Value *args, FVM_Value *, void *data)
{
    Events &events = *static_cast<Events *>(data);
    Stage3DDeviceLease *lease = context3d_live_lease(*events.owner);
    if (argc != 1 || !lease)
    {
        return FVM_ERROR;
    }
    if (load_name(args[0], "textureReady") && pixels(*lease, events.success, true, events.faces) &&
        !stage3d_atf_pending(*lease, events.success))
    {
        ++events.ready;
    }
    else if (load_name(args[0], "error") && pixels(*lease, events.failure, false) &&
        !stage3d_atf_pending(*lease, events.failure))
    {
        ++events.error;
    }
    else
    {
        return FVM_ERROR;
    }
    if (events.dispose)
    {
        context3d_dispose(*events.owner);
    }
    return FVM_OK;
}


/* [GC:] EN: Register both notification types through the normal listener table.
 * RU: Зарегистрировать оба типа уведомлений через штатную таблицу. */
bool listen(FVM_Object &texture, Events &events)
{
    FVM_Object *table = 0;
    CHECK(event_table(texture, true, table) == FVM_OK);
    FVM_Value args[2], method, out;
    fvm_value_string(&method, "addEventListener");
    args[1] = events.callback;
    fvm_value_string(&args[0], "textureReady");
    CHECK(loader_listeners(texture, table, method, 2, args, out) == FVM_OK);
    fvm_value_string(&args[0], "error");
    CHECK(loader_listeners(texture, table, method, 2, args, out) == FVM_OK);
    return true;
}


/* EN: Poll only the public owner boundary; bounded test wait.
 * RU: Опрос только публичной границы владельца с пределом ожидания. */
bool drain(FVM_Context *context, const Events &events, unsigned int ready, unsigned int error)
{
    for (unsigned int i = 0; i < 5000 && (events.ready != ready || events.error != error); ++i)
    {
        int want = 0;
        CHECK(fvm_stage_take_update(context, &want) == FVM_OK && want);
        CHECK(fvm_stage_prepare_render(context) == FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    CHECK(events.ready == ready && events.error == error);
    return true;
}


/* EN: Make an original SWF13 closure without external ASC:
 * saved = function(event:*):void { trace(event.type); }
 * RU: Собрать собственное замыкание SWF13 без внешнего ASC:
 * saved = function(event:*):void { trace(event.type); } */
avm2_test::Bytes film()
{
    using namespace avm2_test;
    const unsigned char header[] = {16,0,46,0,0,0,0,8};
    avm2_test::Bytes abc(header,header+sizeof(header));
    string(abc,"trace");
    string(abc,"type");
    string(abc,"saved");
    string(abc,"flash.events");
    string(abc,"Event");
    string(abc,"TEXTURE_READY");
    string(abc,"constant");
    const unsigned char pools[] = {
        3,0x16,0,0x16,4,0,7,7,1,1,7,1,2,7,1,3,7,2,5,7,1,6,7,1,7, // QNames / QName.
        2,0,0,0,0,1,0,0,0,0, // Init and one-argument callback / Init и callback.
        0,0,1,0,2,3,0,1,0,0,6,0,2,0,0,2 // Two slots and two bodies / Два слота и два тела.
    };
    abc.insert(abc.end(),pools,pools+sizeof(pools));
    const unsigned char init[] = {0xd0,0x30,0xd0,0x40,1,0x6d,1,0xd0,0x60,4,0x66,5,0x6d,2,0x47};
    const unsigned char callback[] = {0x5d,1,0xd1,0x66,2,0x4f,1,1,0x47};
    body(abc,0,2,1,0,1,init,sizeof(init));
    body(abc,1,2,2,1,1,callback,sizeof(callback));
    return movie(abc,0,false,13);
}


/* [GC:] EN: Drive the Stage of the verified SWF13 and its ABC listener.
 * RU: Управлять Stage проверенного SWF13 и его ABC-слушателем. */
bool run(FVM_Context *context)
{
    const avm2_test::Bytes image = film();
    Events events;
    CHECK(fvm_load_memory(context,&image[0],image.size()) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    FVM_Object *document = 0;
    CHECK(fvm_swf_root(context,&document) == FVM_OK && document);
    CHECK(fvm_avm1_set_trace_rooted(context,observed,&events,0) == FVM_OK);
    CHECK(fvm_movieclip_advance(context,document,1) == FVM_OK);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(document->resource_result.object));
    CHECK(plan && plan->entries.size() == 1 && plan->entries[0].state.values.size() == 3 &&
        load_name(plan->entries[0].state.values[2],"textureReady"));
    events.callback = plan->entries[0].state.values[1];
    CHECK(events.callback.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope callback_root(context,events.callback.object);
    CHECK(fvm_stage3d_configure(context,1,0) == FVM_OK);
    FVM_Object *stage = 0;
    CHECK(main_stage(context,true,stage) == FVM_OK && stage);
    FVM_Value planes;
    CHECK(read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *plane = load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    FVM_Object *owner = load_object(plane,PlaneContext);
    CHECK(owner);
    FVM_ObjectRootScope owner_root(context, owner);
    Stage3DDeviceLease *lease = context3d_live_lease(*owner);
    CHECK(lease && lease->device);
    events.owner = owner;
    FVM_Value source, texture, failed, cancelled, out;
    CHECK(new_byte_array(context,3,source) == FVM_OK);
    FVM_ObjectRootScope source_root(context, source.object);
    ByteArray *bytes = byte_array(context,source);
    CHECK(bytes);
    bytes->data.assign(red,red+sizeof(red));
    bytes->position = 1;
    bytes->little = true;
    CHECK(create(*owner,texture) == FVM_OK);
    FVM_WeakObjectRef weak(*texture.object);
    FVM_GraphicsHandle first;
    CHECK(stage3d_texture_handle(context,lease,texture,first) == FVM_OK);
    events.success = first;
    CHECK(listen(*texture.object,events));
    CHECK(upload(*texture.object,source,true) == FVM_OK && pixels(*lease,first,false));
    CHECK(bytes->position == 1 && bytes->little && events.ready == 0);
    CHECK(upload(*texture.object,source,false) == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK);
    CHECK(upload(*texture.object,source,true) == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK);
    /* [GC:] Drop the only guest reference and mutate the source before render.
     * RU: Снять единственную ссылку гостя и изменить вход до render. */
    texture = fvm_movieclip_storage::object(0);
    bytes->data.assign(broken,broken+sizeof(broken));
    CHECK(fvm_gc_collect(context,0) == FVM_OK && weak.get());
    CHECK(create(*owner,failed) == FVM_OK);
    FVM_ObjectRootScope failed_root(context, failed.object);
    CHECK(stage3d_texture_handle(context,lease,failed,events.failure) == FVM_OK);
    CHECK(listen(*failed.object,events) && upload(*failed.object,source,true) == FVM_OK);
    CHECK(create(*owner,cancelled) == FVM_OK);
    FVM_ObjectRootScope cancelled_root(context, cancelled.object);
    CHECK(listen(*cancelled.object,events) && upload(*cancelled.object,source,true) == FVM_OK);
    CHECK(call(*cancelled.object,NativeTexture,"dispose",0,0,out) == FVM_OK);
    CHECK(drain(context,events,1,1)); // Snapshot, decode failure and cancellation.
    CHECK(fvm_gc_collect(context,0) == FVM_OK && !weak.get());
    CHECK(fvm_stage_prepare_render(context) == FVM_OK && events.ready == 1 && events.error == 1);
    /* EN: CubeTexture uses the same event path; all six faces are published.
     * RU: CubeTexture использует тот же путь события; публикуются все шесть граней. */
    FVM_Value cube_args[3];
    fvm_value_number(&cube_args[0],2);
    fvm_value_string(&cube_args[1],"compressed");
    fvm_value_boolean(&cube_args[2],false);
    CHECK(call(*owner,NativeContext3D,"createCubeTexture",3,cube_args,texture) == FVM_OK);
    {
        FVM_ObjectRootScope cube_root(context,texture.object);
        events.faces = 6;
        CHECK(stage3d_texture_handle(context,lease,texture,events.success) == FVM_OK);
        bytes->data.assign(red,red+12);
        bytes->data[7] = 106;
        bytes->data[8] = 131;
        for (unsigned int face = 0; face < 6; ++face)
        {
            for (size_t offset = 12; offset < 29; ++offset)
            {
                bytes->data.push_back(red[offset]);
            }
        }
        FVM_Value args[3];
        args[0] = source;
        fvm_value_number(&args[1],2);
        fvm_value_boolean(&args[2],true);
        CHECK(listen(*texture.object,events));
        CHECK(call(*texture.object,NativeCubeTexture,"uploadCompressedTextureFromByteArray",3,args,out) == FVM_OK);
        CHECK(drain(context,events,2,1));
    }
    events.faces = 1;
    /* EN: Saturate the descriptor cap without polling; cancel all jobs on loss.
     * RU: Исчерпать записи без опроса; отменить все при потере устройства. */
    bytes->data.assign(red,red+sizeof(red));
    for (unsigned int i = 0; i < ContextAtfLimit+1U; ++i)
    {
        CHECK(create(*owner,texture) == FVM_OK);
        CHECK(upload(*texture.object,source,true) ==
            (i < ContextAtfLimit ? FVM_OK : FVM_OUT_OF_MEMORY));
    }
    CHECK(fvm_gc_collect(context,0) == FVM_OK);
    CHECK(fvm_stage3d_lose(context,0) == FVM_OK && !context3d_live_lease(*owner));
    CHECK(fvm_stage_prepare_render(context) == FVM_OK);
    owner = load_object(plane,PlaneContext);
    CHECK(owner && owner != events.owner);
    FVM_ObjectRootScope recreated_root(context, owner);
    events.owner = owner;
    events.dispose = true;
    CHECK(create(*owner,texture) == FVM_OK);
    FVM_ObjectRootScope new_root(context,texture.object);
    CHECK(stage3d_texture_handle(context,context3d_live_lease(*owner),texture,events.success) == FVM_OK);
    CHECK(listen(*texture.object,events) && upload(*texture.object,source,true) == FVM_OK);
    CHECK(drain(context,events,3,1) && !context3d_live_lease(*owner));
    CHECK(fvm_stage_prepare_render(context) == FVM_OK && events.ready == 3 && events.error == 1);
    /* [GC:] EN: Reload with undrained work. The old plane/lease must not
     * publish into the replacement movie, even when a result is already ready.
     * RU: Перезагрузка при непрочитанной работе. Старый слой/запись не
     * публикуют результат в новый фильм, даже если результат уже готов. */
    CHECK(stage3d_request(*plane) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    owner = load_object(plane,PlaneContext);
    CHECK(owner);
    FVM_ObjectRootScope reload_root(context,owner);
    events.owner = owner;
    events.dispose = false;
    CHECK(create(*owner,texture) == FVM_OK);
    CHECK(listen(*texture.object,events) && upload(*texture.object,source,true) == FVM_OK);
    CHECK(fvm_load_memory(context,&image[0],image.size()) == FVM_OK && !owner->resource);
    CHECK(fvm_stage_prepare_render(context) == FVM_OK && events.ready == 3 && events.error == 1);
    return true;
}
}


/* EN: Verify the ABC callbacks independently in each available engine.
 * RU: Проверить ABC-callback независимо в каждом доступном движке. */
bool engine(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    FVM_Context *context = 0;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool ok = fvm_context_create(runtime,&context) == FVM_OK &&
        fvm_execution_set_mode(context,mode,0) == FVM_OK &&
        fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK && run(context) &&
        fvm_execution_get_stats(context,&stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
            stats.interpreter_entries && !stats.native_entries);
    fvm_context_destroy(context);
    std::printf("AVM2 Stage3D ATF async engine %d: %s\n",mode,ok ? "PASS" : "FAIL");
    return ok;
}


/* EN: Run normal owner/GC lifecycle in an isolated runtime.
 * RU: Запустить обычный жизненный цикл владельца и GC в отдельной среде. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    const bool created = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config,&runtime) == FVM_OK;
    const bool ok = created && engine(runtime,FVM_EXECUTION_INTERPRETER) &&
        (!fvm_jit_available() || engine(runtime,FVM_EXECUTION_JIT));
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
