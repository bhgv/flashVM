/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original mixed-domain ABC verifies StageVideo camera admission,
 * real owner frames, reflection, bound methods and retirement without ASC.
 * RU: Собственный ABC смешанных доменов проверяет допуск камеры StageVideo,
 * кадры владельца, рефлексию, связанные методы и удаление без ASC.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/abc_ids.h"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/stage_video_objects.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/avm1_camera.h"
#include "flashvm/avm2_api_profile.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage_video.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "StageVideo camera:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;


enum Closure
{
    Read = 1,   /* Read the versioned bound method. / Читать связанный метод. */
    Has,        /* hasOwnProperty / Собственное свойство. */
    In,         /* in / Наличие свойства. */
    Attach,     /* Call with typed source. / Привязка источника. */
    Invoke,     /* Invoke a captured method. / Вызвать захваченный метод. */
    Camera,     /* Get the current source, not a C-only object. / Получить текущий источник. */
    Write,      /* Attempt to replace the method. / Попытка записи. */
    Stream,     /* Old attachNetStream remains usable. / Прежний метод. */
    NoArg,      /* Wrong arity. / Неверная арность. */
    Width,      /* Read displayed videoWidth. / Читать ширину. */
    Listener,   /* Trace status after owner publication. / Trace после публикации. */
    End         /* Sentinel. / Конец. */
};


/* EN: Build ABC with a public namespace, qualified Camera and eleven closures.
 * The same bytecode is authored independently for each admitted SWF version.
 * RU: Собрать ABC с открытым пространством, классом Camera и 11 замыканиями.
 * Для каждой версии независимо создаётся контейнер того же ABC. */
Bytes film(unsigned char version)
{
    using avm2_test::string;
    using avm2_test::body;
    const unsigned char prefix[] = {16,0,46,0,0,0,0,21};
    Bytes abc(prefix,prefix+sizeof(prefix));
    const char *names[] = {"attachCamera","hasOwnProperty","attachNetStream","flash.media",
        "Camera","getCamera","videoWidth","trace","status",
        "read","has","in","attach","invoke","camera","write","stream","noArg","width","listener"};
    for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char namespaces[] = {3,0x16,0,0x16,4,0,20};
    abc.insert(abc.end(),namespaces,namespaces+sizeof(namespaces));
    // QName 4 is Camera; skip package string 4. / QName 4 — Camera, без строки пакета.
    for (unsigned char i = 1; i < 20; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == 4 ? 2 : 1);
        abc.push_back(i < 4 ? i : i+1);
    }
    abc.push_back(End);
    const unsigned char counts[] = {0,1,1,1,2,2,0,1,2,1,1,1};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        abc.push_back(8+i);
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
    body(abc,0,2,1,0,1,&init[0],init.size());
    const unsigned char read[] = {0xd1,0x66,1,0x48};
    const unsigned char has[] = {0xd1,0x2c,1,0x46,2,1,0x48};
    const unsigned char in[] = {0x2c,1,0xd1,0xb4,0x48};
    const unsigned char attach[] = {0xd1,0xd2,0x4f,1,1,0x47};
    const unsigned char invoke[] = {0xd1,0x20,0xd2,0x41,1,0x48};
    const unsigned char camera[] = {0x60,4,0x46,5,0,0x48};
    const unsigned char write[] = {0xd1,0x20,0x61,1,0x47};
    const unsigned char stream[] = {0xd1,0xd2,0x4f,3,1,0x47};
    const unsigned char noarg[] = {0xd1,0x4f,1,0,0x47};
    const unsigned char width[] = {0xd1,0x66,6,0x48};
    const unsigned char listener[] = {0x5d,7,0xd1,0x66,8,0x4f,7,1,0x47};
    body(abc,Read,1,2,1,1,read,sizeof(read));
    body(abc,Has,2,2,1,1,has,sizeof(has));
    body(abc,In,2,2,1,1,in,sizeof(in));
    body(abc,Attach,2,3,1,1,attach,sizeof(attach));
    body(abc,Invoke,3,3,1,1,invoke,sizeof(invoke));
    body(abc,Camera,1,1,1,1,camera,sizeof(camera));
    body(abc,Write,2,2,1,1,write,sizeof(write));
    body(abc,Stream,2,3,1,1,stream,sizeof(stream));
    body(abc,NoArg,1,2,1,1,noarg,sizeof(noarg));
    body(abc,Width,1,2,1,1,width,sizeof(width));
    body(abc,Listener,2,2,1,1,listener,sizeof(listener));
    return avm2_test::movie(abc,0,false,version);
}


/* [GC:] EN: Borrow the declaring movie's rooted closure.
 * RU: Заимствовать замыкание удерживаемого объявляющего фильма. */
FVM_Object *closure(FVM_Object *clip, Closure method)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return 0;
    }
    const FVM_Value value = plan->entries[0].state.values[method];
    return value.type == FVM_VALUE_OBJECT ? value.object : 0;
}


/* [GC:] EN: Execute actual ABC with rooted arguments in its declaring domain.
 * RU: Исполнить ABC с удерживаемыми аргументами в домене объявления. */
FVM_Result call(FVM_Object *clip, Closure method, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,closure(clip,method),receiver,count,args,1024*1024,0,work,out);
}


/* EN: Check exact ActionScript error ID, then clear the pending exception root.
 * RU: Сверить точный errorID ActionScript, затем снять корень исключения. */
bool fault(FVM_Context *context, FVM_Result result, int expected)
{
    FVM_Value error, id;
    CHECK(result == FVM_EXCEPTION && fvm_exception_get(context,&error) == FVM_OK &&
        error.type == FVM_VALUE_OBJECT && fvm_object_get(context,error.object,"errorID",&id) == FVM_OK &&
        id.type == FVM_VALUE_NUMBER && id.number == expected);
    CHECK(fvm_exception_clear(context) == FVM_OK);
    return true;
}


/* EN: Compare method lookup, hasOwnProperty, in, writing and direct invocation.
 * RU: Сверить чтение метода, hasOwnProperty, in, запись и прямой вызов. */
bool gate(FVM_Object *clip, const FVM_Value &plane, bool allowed)
{
    FVM_Context *context = clip->owner;
    FVM_Value out;
    CHECK(call(clip,Has,1,&plane,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN &&
        bool(out.boolean) == allowed);
    CHECK(call(clip,In,1,&plane,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN &&
        bool(out.boolean) == allowed);
    if (allowed)
    {
        CHECK(call(clip,Read,1,&plane,out) == FVM_OK && out.type == FVM_VALUE_OBJECT &&
            out.object && out.object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION);
        CHECK(fault(context,call(clip,Write,1,&plane,out),FVM_AVM2_READ_ONLY_ERROR));
        CHECK(fault(context,call(clip,NoArg,1,&plane,out),FVM_AVM2_ARGUMENT_COUNT_ERROR));
    }
    else
    {
        FVM_Value args[2];
        args[0] = plane;
        fvm_value_undefined(&args[1]);
        CHECK(fault(context,call(clip,Read,1,&plane,out),FVM_AVM2_SEALED_READ_ERROR));
        CHECK(fault(context,call(clip,Write,1,&plane,out),FVM_AVM2_SEALED_WRITE_ERROR));
        CHECK(fault(context,call(clip,Attach,2,args,out),FVM_AVM2_SEALED_READ_ERROR));
    }
    return true;
}


/* EN: Deliver a padded original picture, then overwrite the caller storage.
 * RU: Доставить исходный кадр с padding, затем перезаписать память хоста. */
bool picture(FVM_Context *context)
{
    unsigned char rgba[] = {255,0,0,255,0,255,0,255,42,42,42,42,
                            0,0,255,255,255,255,255,255,42,42,42,42};
    FVM_MediaFrame frame;
    std::memset(&frame,0,sizeof(frame));
    frame.kind = FVM_MEDIA_VIDEO;
    frame.data = rgba;
    frame.size = sizeof(rgba);
    frame.width = frame.height = 2;
    frame.stride = 12;
    const FVM_Result result = fvm_avm1_camera_frame(context,&frame);
    std::memset(rgba,0,sizeof(rgba));
    CHECK(result == FVM_OK);
    return true;
}


/* EN: Verify exact owner state and optionally the copied RGBA bytes.
 * RU: Сверить состояние владельца и при необходимости точные байты RGBA. */
bool state(FVM_Context *context, unsigned int index, bool attached, bool loaded, unsigned long *revision = 0)
{
    FVM_StageVideoInfo info;
    info.struct_size = sizeof(info);
    CHECK(fvm_stage_video_info(context,index,&info) == FVM_OK &&
        bool(info.attached) == attached && info.frame_status == (loaded ? FVM_OK : FVM_NOT_FOUND) &&
        info.video_width == (loaded ? 2U : 0U) && info.video_height == (loaded ? 2U : 0U) &&
        info.frame_bytes == (loaded ? 16U : 0U));
    if (loaded)
    {
        const unsigned char expected[] = {255,0,0,255,0,255,0,255,0,0,255,255,255,255,255,255};
        unsigned char rgba[16] = {};
        CHECK(fvm_stage_video_copy(context,index,info.revision,rgba,sizeof(rgba)) == FVM_OK &&
            !std::memcmp(rgba,expected,sizeof(rgba)));
    }
    if (revision)
    {
        *revision = info.revision;
    }
    return true;
}


/* EN: Receive the genuine ABC listener's trace with the observed status.
 * RU: Принять trace настоящего ABC-слушателя с наблюдаемым состоянием. */
FVM_Result notice(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *args,
    FVM_Value *, void *data)
{
    std::vector<std::string> &events = *static_cast<std::vector<std::string> *>(data);
    if (argc != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_ERROR;
    }
    events.push_back(std::string(args[0].string,fvm_value_string_size(&args[0])));
    return FVM_OK;
}


/* [GC:] EN: Register the real listener on the rooted StageVideo receiver.
 * RU: Зарегистрировать настоящее замыкание на удерживаемом StageVideo. */
bool listen(FVM_Object *clip, FVM_Object *plane)
{
    FVM_Object *table = 0;
    FVM_Value args[2], method, ignored;
    fvm_value_string(&method,"addEventListener");
    fvm_value_string(&args[0],"renderState");
    args[1] = fvm_movieclip_storage::object(closure(clip,Listener));
    CHECK(event_table(*plane,true,table) == FVM_OK &&
        loader_listeners(*plane,table,method,2,args,ignored) == FVM_OK);
    return true;
}


/* EN: Check that notifications occur once at an owner render boundary.
 * RU: Проверить однократное уведомление на границе вывода владельца. */
bool notified(FVM_Context *context, std::vector<std::string> &events, size_t count, const char *status)
{
    CHECK(events.size() == count-1 && fvm_stage_prepare_render(context) == FVM_OK &&
        events.size() == count && events.back() == status &&
        fvm_stage_prepare_render(context) == FVM_OK && events.size() == count);
    return true;
}


/* [GC:] EN: Drive both planes through shared current camera, stale captured
 * method, source replacement, mute and handle retirement using real ABC.
 * RU: Провести две плоскости через общую камеру, устаревшие методы,
 * замену источника, mute и удаление объектов через настоящий ABC. */
bool lifecycle(FVM_Object *modern, FVM_Object *old, const FVM_Value &plane, const FVM_Value &second)
{
    FVM_Context *context = modern->owner;
    FVM_Value source, method, out, args[2];
    CHECK(call(modern,Camera,0,0,source) == FVM_OK && source.type == FVM_VALUE_NULL);
    CHECK(fvm_avm1_set_camera_source(context,"Authorized A") == FVM_OK &&
        call(modern,Camera,0,0,source) == FVM_OK && source.type == FVM_VALUE_OBJECT &&
        source.object == context->avm1_camera);
    FVM_ObjectRootScope source_root(context,source.object);
    CHECK(call(modern,Read,1,&plane,method) == FVM_OK);
    FVM_ObjectRootScope method_root(context,method.object);
    args[0] = plane;
    fvm_value_number(&args[1],123);
    CHECK(fault(context,call(modern,Attach,2,args,out),FVM_AVM2_COERCION_ERROR) &&
        state(context,0,false,false));
    std::vector<std::string> events;
    CHECK(fvm_avm1_set_trace_rooted(context,notice,&events,0) == FVM_OK &&
        listen(modern,plane.object) && notified(context,events,1,"unavailable"));
    args[1] = source;
    CHECK(call(modern,Attach,2,args,out) == FVM_OK && state(context,0,true,false));
    args[0] = second;
    CHECK(call(modern,Attach,2,args,out) == FVM_OK && state(context,1,true,false));
    CHECK(picture(context) && notified(context,events,2,"software"));
    unsigned long first = 0, again = 0;
    CHECK(state(context,0,true,true,&first) && state(context,1,true,true));
    CHECK(call(modern,Width,1,&plane,out) == FVM_OK && out.type == FVM_VALUE_NUMBER && out.number == 2);
    args[0] = method;
    CHECK(call(modern,Invoke,2,args,out) == FVM_OK && state(context,0,true,true,&again) && first == again);
    // Old caller cannot bypass admission using a method captured by a newer movie.
    // Старый вызывающий не обходит допуск с методом, захваченным новым фильмом.
    fvm_value_undefined(&args[1]);
    CHECK(fault(context,call(old,Invoke,2,args,out),FVM_AVM2_SEALED_READ_ERROR) &&
        state(context,0,true,true,&again) && again == first);
    args[0] = plane;
    CHECK(fault(context,call(old,Attach,2,args,out),FVM_AVM2_SEALED_READ_ERROR) &&
        state(context,0,true,true,&again) && again == first);
    CHECK(fvm_avm1_camera_frame(context,0) == FVM_OK && state(context,0,true,false) &&
        state(context,1,true,false) && notified(context,events,3,"unavailable"));
    CHECK(picture(context) && notified(context,events,4,"software") &&
        fvm_gc_collect(context,0) == FVM_OK && state(context,0,true,true));
    // Old attachNetStream(null) retains its established detach semantics.
    // Старый attachNetStream(null) сохраняет семантику отвязки.
    args[0] = second;
    CHECK(call(old,Stream,2,args,out) == FVM_OK && state(context,1,false,false) && state(context,0,true,true));
    args[0] = second;
    args[1] = source;
    CHECK(call(modern,Attach,2,args,out) == FVM_OK && state(context,1,true,true));
    CHECK(fvm_avm1_set_camera_source(context,"Authorized B") == FVM_OK && state(context,0,false,false) &&
        state(context,1,false,false) && notified(context,events,5,"unavailable"));
    args[0] = plane;
    CHECK(fault(context,call(modern,Attach,2,args,out),2004) && state(context,0,false,false));
    CHECK(call(modern,Camera,0,0,out) == FVM_OK && out.type == FVM_VALUE_OBJECT &&
        out.object == context->avm1_camera && out.object != source.object);
    args[1] = out;
    CHECK(call(modern,Attach,2,args,out) == FVM_OK && picture(context) &&
        notified(context,events,6,"software") && state(context,0,true,true));
    CHECK(fvm_avm1_set_camera_source(context,0) == FVM_OK && state(context,0,false,false) &&
        notified(context,events,7,"unavailable"));
    CHECK(fvm_avm1_set_trace_rooted(context,0,0,0) == FVM_OK);
    CHECK(fvm_stage_video_configure(context,0) == FVM_OK &&
        fvm_stage_video_configure(context,2) == FVM_OK);
    args[0] = method;
    fvm_value_undefined(&args[1]);
    CHECK(fault(context,call(modern,Invoke,2,args,out),2014) && state(context,0,false,false));
    return true;
}


/* [GC:] EN: Load every SWF13..17 as separate declaring domains sharing one Stage.
 * RU: Загрузить SWF13..17 отдельными доменами объявления на общей Stage. */
bool run(FVM_Context *context, unsigned char first, FVM_AVM2ApiProfile profile)
{
    const Bytes main = film(first);
    FVM_Object *root = 0, *clips[5] = {};
    CHECK(fvm_context_set_avm2_api_profile(context,profile) == FVM_OK &&
        fvm_load_memory(context,&main[0],main.size()) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root(context,&root) == FVM_OK && fvm_movieclip_advance(context,root,1) == FVM_OK);
    clips[first-13] = root;
    for (unsigned char version = 13; version <= 17; ++version)
    {
        if (version != first)
        {
            const Bytes nested = film(version);
            CHECK(fvm_movieclip_load_swf(context,&nested[0],nested.size(),"other",&clips[version-13]) == FVM_OK &&
                fvm_gc_pin(context,clips[version-13]) == FVM_OK &&
                fvm_movieclip_advance(context,clips[version-13],1) == FVM_OK);
        }
    }
    FVM_Object *stage = 0;
    FVM_Value planes;
    CHECK(fvm_stage_video_configure(context,2) == FVM_OK && main_stage(context,true,stage) == FVM_OK &&
        read_stage_videos(*stage,0,planes) == FVM_OK);
    FVM_ObjectRootScope planes_root(context,planes.object);
    VectorValue *vector = vector_value(context,planes);
    CHECK(vector && vector->elements.size() == 2);
    const FVM_Value plane = vector->elements[0], second = vector->elements[1];
    const bool allowed = profile == FVM_AVM2_API_AUTO || profile == FVM_AVM2_API_FP11_4;
    for (unsigned int i = 0; i < 5; ++i)
    {
        CHECK(gate(clips[i],plane,allowed && i == 4));
    }
    if (allowed)
    {
        CHECK(lifecycle(clips[4],clips[0],plane,second));
    }
    for (unsigned int i = 0; i < 5; ++i)
    {
        if (clips[i] != root)
        {
            CHECK(fvm_gc_unpin(context,clips[i]) == FVM_OK);
        }
    }
    return true;
}


/* EN: Test profiles, root orders and actual execution engines separately.
 * RU: Отдельно проверить профили, порядок загрузки и настоящие движки. */
bool engine(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_3,FVM_AVM2_API_FP11_4};
    for (size_t i = 0; i < sizeof(profiles)/sizeof(profiles[0]); ++i)
    {
        for (unsigned char first = 13; first <= 17; first += 4)
        {
            FVM_Context *context = 0;
            FVM_ExecutionStats stats;
            stats.struct_size = sizeof(stats);
            const bool ok = fvm_context_create(runtime,&context) == FVM_OK &&
                fvm_execution_set_mode(context,mode,0) == FVM_OK &&
                fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                run(context,first,profiles[i]) && fvm_execution_get_stats(context,&stats) == FVM_OK &&
                (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                    stats.interpreter_entries && !stats.native_entries);
            fvm_context_destroy(context);
            if (!ok)
            {
                std::fprintf(stderr,"engine=%d root=%u profile=%d\n",mode,unsigned(first),profiles[i]);
                return false;
            }
        }
    }
    return true;
}
}


/* EN: Run both engines using synthetic original frames, no camera or ASC SDK.
 * RU: Запустить оба движка с собственными кадрами без устройства и ASC SDK. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK &&
        engine(runtime,FVM_EXECUTION_INTERPRETER) &&
        (!fvm_jit_available() || engine(runtime,FVM_EXECUTION_JIT));
    fvm_runtime_destroy(runtime);
    std::printf("StageVideo.attachCamera mixed domains, bound method, lifecycle: %s (JIT %d)\n",
        ok ? "PASS" : "FAIL", fvm_jit_available() ? 1 : 0);
    return ok ? 0 : 1;
}
