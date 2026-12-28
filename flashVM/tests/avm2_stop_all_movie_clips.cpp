/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF20/21/24 test of recursive playback control and sandbox boundaries.
 * RU: Авторская проверка рекурсивной остановки и границ sandbox в SWF20/21/24.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/graphics.hpp"
#include "../src/avm2/loader.hpp"
#include "../src/avm2/script.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/standard/movieclip_order.hpp"
#include "../src/standard/movieclip_scene.hpp"
#include "../src/standard/movieclip_state.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "stopAllMovieClips:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;

const unsigned long TestBudget = 1000000UL; /* Native/guest shared work ceiling / Общий бюджет. */

enum Closure
{
    Direct = 1, /* Normal call / Прямой вызов. */
    Read,       /* Bound method / Связанный метод. */
    In,         /* Membership / Наличие. */
    Has,        /* Native trait query / Проверка свойства. */
    Invoke,     /* Invoke retained method / Вызов сохранённого метода. */
    BadArity,   /* Wrong argument count / Лишний аргумент. */
    Grant,      /* Explicit allowDomain / Разрешение allowDomain. */
    End         /* Number of methods / Число методов. */
};


/* EN: Author real ABC closures and a three-frame timeline for version.
 * RU: Создать ABC-замыкания и трёхкадровый таймлайн для version. */
Bytes film(unsigned char version)
{
    const char *names[] = {"stopAllMovieClips", "hasOwnProperty", "flash.system", "Security", "allowDomain",
                          "direct", "read", "inMember", "has", "invoke", "badArity", "grant"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,13};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char namespaces[] = {3,0x16,0,0x16,3,0,13};
    abc.insert(abc.end(),namespaces,namespaces+sizeof(namespaces));
    for (unsigned char i = 1; i < 13; ++i)
    {
        const unsigned char name[] = {7,static_cast<unsigned char>(i == 4 ? 2 : 1),i};
        abc.insert(abc.end(),name,name+sizeof(name));
    }
    abc.push_back(End);
    for (unsigned char i = 0; i < End; ++i)
    {
        abc.push_back(i ? 1 : 0);
        abc.insert(abc.end(),i ? 4 : 3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(5+i),0,i,0,0};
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
    const unsigned char direct[] = {0xd1,0x4f,1,0,0x47};
    const unsigned char read[] = {0xd1,0x66,1,0x48};
    const unsigned char in[] = {0x2c,1,0xd1,0xb4,0x48};
    const unsigned char has[] = {0xd1,0x2c,1,0x46,2,1,0x48};
    const unsigned char invoke[] = {0xd1,0x20,0x41,0,0x48};
    const unsigned char bad[] = {0xd1,0x26,0x4f,1,1,0x47};
    const unsigned char grant[] = {0x60,4,0xd1,0x4f,5,1,0x47};
    body(abc,Direct,1,2,1,1,direct,sizeof(direct));
    body(abc,Read,1,2,1,1,read,sizeof(read));
    body(abc,In,2,2,1,1,in,sizeof(in));
    body(abc,Has,2,2,1,1,has,sizeof(has));
    body(abc,Invoke,2,2,1,1,invoke,sizeof(invoke));
    body(abc,BadArity,2,2,1,1,bad,sizeof(bad));
    body(abc,Grant,2,2,1,1,grant,sizeof(grant));
    Bytes swf = movie(abc,0,false,version);
    swf.resize(swf.size()-2);
    swf[12] = 3;
    tag(swf,1);
    tag(swf,1);
    tag(swf,0);
    for (size_t i = 0; i < 4; ++i)
    {
        swf[4+i] = static_cast<unsigned char>(swf.size() >> (i*8));
    }
    return swf;
}


/* [GC:] EN: Invoke the closure in the declaring SWF on a rooted argument.
 * RU: Вызвать замыкание в объявляющем SWF с удерживаемым аргументом. */
FVM_Result call(FVM_Object *clip, Closure method, const FVM_Value &arg, FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,plan->entries[0].state.values[method].object,
                           receiver,1,&arg,1024*1024,0,work,out);
}


/* EN: Read native playback state independently of the AS3 method under test.
 * RU: Прочитать состояние таймлайна независимо от проверяемого метода AS3. */
bool playing(FVM_Object *clip, bool expected)
{
    FVM_MovieClipPlaybackInfo info;
    info.struct_size = sizeof(info);
    return fvm_movieclip_get_playback_info(clip->owner,clip,&info) == FVM_OK && bool(info.playing) == expected;
}


/* EN: Reset a fixture's play flag without rewinding or executing script.
 * RU: Возобновить флаг воспроизведения без перемотки/вызова сценария. */
bool play(FVM_Object *clip)
{
    return fvm_movieclip_frame_control(clip->owner,clip,FVM_EXEC_PLAY,0,0) == FVM_OK && playing(clip,true);
}


/* EN: Attach a retained native child while retaining its defining movie.
 * RU: Присоединить удерживаемого потомка, сохранив объявляющий фильм. */
bool attach(FVM_Object *parent, FVM_Object *child)
{
    using namespace fvm_scene_order;
    FVM_Object *table = 0;
    FVM_ExecutionWorkScope work(parent->owner);
    Order order;
    return fvm_movieclip_scene_children(parent,&table) == FVM_OK &&
        fvm_scene_order::read(*table,order,work) == FVM_OK &&
        fvm_scene_order::attach(*parent,*table,*child,order,order.size(),work) == FVM_OK;
}


/* EN: Check both membership routes and direct call admission.
 * RU: Сверить оба способа проверки наличия и допуск прямого вызова. */
bool gate(FVM_Object *caller,FVM_Object *clip,bool admitted)
{
    FVM_Value arg = object(clip),out;
    CHECK(call(caller,In,arg,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && bool(out.boolean) == admitted);
    CHECK(call(caller,Has,arg,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && bool(out.boolean) == admitted);
    if (!admitted)
    {
        const FVM_Result read = call(caller,Read,arg,out);
        CHECK(read == FVM_UNSUPPORTED || read == FVM_NOT_FOUND ||
              (read == FVM_OK && out.type == FVM_VALUE_UNDEFINED) ||
              (read == FVM_EXCEPTION && fvm_exception_clear(caller->owner) == FVM_OK));
        const FVM_Result direct = call(caller,Direct,arg,out);
        CHECK(direct == FVM_NOT_FOUND || direct == FVM_UNSUPPORTED ||
              (direct == FVM_EXCEPTION && fvm_exception_clear(caller->owner) == FVM_OK));
    }
    return true;
}


/* [GC:] EN: Build mixed origins, a Sprite containing a Loader and nested movies,
 * a foreign subtree, a sibling, and a detached clip. Exercise real callers.
 * RU: Создать смешанные origin, Sprite с Loader, вложенные фильмы, чужое
 * поддерево, соседа и отсоединённый клип. Проверить реальные вызовы. */
bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile profile)
{
    const Bytes main = film(modern_root ? recent : 20);
    const Bytes sub = film(modern_root ? 20 : recent);
    FVM_Object *root = 0,*child = 0,*foreign = 0,*stage = 0;
    const char home[] = "https://first.example/root.swf";
    const char same[] = "https://first.example/child.swf";
    const char other[] = "https://second.example/foreign.swf";
    CHECK(fvm_context_set_avm2_api_profile(context,profile) == FVM_OK &&
        fvm_load_memory(context,&main[0],main.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context,&root) == FVM_OK &&
        fvm_movieclip_set_source(context,root,home,sizeof(home)-1) == FVM_OK &&
        fvm_movieclip_advance(context,root,1) == FVM_OK &&
        fvm_movieclip_load_swf(context,&sub[0],sub.size(),"child",&child) == FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_set_source(context,child,same,sizeof(same)-1) == FVM_OK &&
        fvm_movieclip_advance(context,child,1) == FVM_OK &&
        fvm_movieclip_load_swf(context,&main[0],main.size(),"foreign",&foreign) == FVM_OK);
    FVM_ObjectRootScope foreign_root(context,foreign);
    CHECK(fvm_movieclip_set_source(context,foreign,other,sizeof(other)-1) == FVM_OK &&
        fvm_movieclip_advance(context,foreign,1) == FVM_OK && main_stage(context,true,stage) == FVM_OK);
    FVM_Object *sprite = 0,*loader = 0,*nested = 0,*sibling = 0,*detached = 0,*shape = 0;
    CHECK(fvm_movieclip_create(context,"sprite",1,&sprite) == FVM_OK);
    FVM_ObjectRootScope sprite_root(context,sprite);
    mark_display(sprite,NativeSprite);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    CHECK(plan);
    {
        FVM_ExecutionWorkScope work(context);
        Script script(context,*plan,0,root,work);
        FVM_Value value;
        CHECK(construct_loader(script,NativeLoader,0,0,value) == FVM_OK);
        loader = value.object;
    }
    FVM_ObjectRootScope loader_root(context,loader);
    CHECK(loader_info(loader));
    CHECK(fvm_movieclip_create(context,"nested",3,&nested) == FVM_OK);
    FVM_ObjectRootScope nested_root(context,nested);
    CHECK(fvm_movieclip_create(context,"sibling",3,&sibling) == FVM_OK);
    FVM_ObjectRootScope sibling_root(context,sibling);
    CHECK(fvm_movieclip_create(context,"detached",3,&detached) == FVM_OK);
    FVM_ObjectRootScope detached_root(context,detached);
    CHECK(fvm_movieclip_create(context,"shape",1,&shape) == FVM_OK);
    FVM_ObjectRootScope shape_root(context,shape);
    mark_display(shape,NativeShape);
    CHECK(attach(root,sprite) && attach(root,sibling) && attach(sprite,loader) &&
        attach(loader,child) && attach(sprite,foreign) && attach(foreign,nested) && attach(sprite,shape));
    CHECK(play(root) && play(child) && play(foreign) && play(nested) && play(sibling) && play(detached) &&
          play(sprite) && play(loader) && play(shape));
    FVM_Object *modern = modern_root ? root : child;
    FVM_Object *old = modern_root ? child : root;
    const bool allowed = profile != FVM_AVM2_API_FP11_7;
    CHECK(gate(old,sprite,false) && gate(modern,sprite,allowed) && gate(modern,shape,false));
    CHECK(playing(root,true) && playing(child,true) && playing(foreign,true) && playing(nested,true));
    if (!allowed)
    {
        return true;
    }
    FVM_Value out,arg = object(sprite),error,id;
    CHECK(call(modern,BadArity,arg,out) == FVM_EXCEPTION && fvm_exception_get(context,&error) == FVM_OK &&
          fvm_object_get(context,error.object,"errorID",&id) == FVM_OK && id.number == 1063 &&
          fvm_exception_clear(context) == FVM_OK && playing(child,true));
    CHECK(call(modern,Read,arg,out) == FVM_OK && out.type == FVM_VALUE_OBJECT &&
        core_function_arity(out.object) == 0);
    FVM_Value bound = out;
    FVM_ObjectRootScope method_root(context,bound.object);
    CHECK(fvm_gc_collect(context,0) == FVM_OK);
    const FVM_Result denied = call(old,Invoke,bound,out);
    CHECK(denied != FVM_OK && (denied != FVM_EXCEPTION || fvm_exception_clear(context) == FVM_OK) && playing(child,true));
    const FVM_Result invoked = call(modern,Invoke,bound,out);
    CHECK(invoked == FVM_OK && out.type == FVM_VALUE_UNDEFINED && playing(child,false) && playing(root,true) &&
        playing(sibling,true) && playing(foreign,true) && playing(nested,true) && playing(detached,true) &&
        playing(sprite,true) && playing(loader,true) && playing(shape,true));
    // A native event loop may deliver the saved bound callback with no active guest.
    // Доставка сохранённого callback циклом хоста без активного гостя.
    CHECK(play(child) && !context->avm2_calling_movie);
    {
        FVM_ExecutionWorkScope work(context);
        FVM_Value receiver;
        fvm_value_undefined(&receiver);
        CHECK(invoke_function(context,bound.object,receiver,0,0,1024*1024,0,work,out) == FVM_OK &&
            playing(child,false) && playing(foreign,true) && playing(nested,true));
    }
    CHECK(fvm_movieclip_advance(context,child,1) == FVM_OK);
    FVM_MovieClipPlaybackInfo before,after;
    before.struct_size = sizeof(before);
    after.struct_size = sizeof(after);
    CHECK(fvm_movieclip_get_playback_info(context,child,&before) == FVM_OK &&
        fvm_movieclip_advance(context,child,1) == FVM_OK &&
        fvm_movieclip_get_playback_info(context,child,&after) == FVM_OK && before.frame == after.frame);
    CHECK(play(child) && call(modern,Direct,object(loader),out) == FVM_OK && playing(child,false) &&
          playing(loader,true) && playing(foreign,true) && play(child));
    // Explicit remote grant opens the subtree without changing the caller's movie.
    // Явное разрешение открывает поддерево, не меняя вызывающий фильм.
    fvm_value_string(&arg,"first.example");
    CHECK(call(foreign,Grant,arg,out) == FVM_OK);
    // Force work exhaustion during the prepared traversal, not after a partial stop.
    // Исчерпать общий бюджет обхода до изменения таймлайнов.
    for (unsigned int i = 0; i < 32; ++i)
    {
        FVM_Object *extra = 0;
        CHECK(fvm_movieclip_create(context,"budget",3,&extra) == FVM_OK);
        FVM_ObjectRootScope extra_root(context,extra);
        CHECK(attach(sibling,extra) && play(extra));
    }
    {
        FVM_ExecutionWorkScope outer(context);
        context->avm1_steps = TestBudget-40;
        const FVM_Result exhausted = call(modern,Direct,object(stage),out);
        CHECK(exhausted == FVM_ERROR && context->avm1_steps == TestBudget &&
              playing(root,true) && playing(child,true) && playing(foreign,true) &&
              playing(nested,true) && playing(sibling,true));
    }
    CHECK(call(modern,Direct,object(stage),out) == FVM_OK && playing(root,false) &&
        playing(child,false) && playing(foreign,false) && playing(nested,false) &&
        playing(sibling,false) && playing(detached,true));
    CHECK(fvm_movieclip_storage::parent(child) == loader && fvm_movieclip_storage::parent(foreign) == sprite &&
        fvm_movieclip_storage::parent(nested) == foreign);
    CHECK(play(child) && call(modern,Direct,object(child),out) == FVM_OK && playing(child,false));
    return true;
}
}


/* EN: Cross version boundary 20/21 and later 24, both root orders, caps and engines.
 * RU: Проверить границу 20/21 и версию 24, оба порядка, профили и движки. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK)
    {
        return 1;
    }
    config.instruction_limit = TestBudget;
    if (fvm_runtime_create(&config,&runtime) != FVM_OK)
    {
        return 1;
    }
    const unsigned char versions[] = {21,24};
    const FVM_AVM2ApiProfile profiles[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_7,
        FVM_AVM2_API_FP11_8,FVM_AVM2_API_FP13};
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok = true;
    for (size_t v = 0; v < sizeof(versions)/sizeof(*versions); ++v)
    {
        for (size_t p = 0; p < sizeof(profiles)/sizeof(*profiles); ++p)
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
                        run(context,versions[v],order != 0,profiles[p]) &&
                        fvm_gc_collect(context,0) == FVM_OK && fvm_execution_get_stats(context,&stats) == FVM_OK &&
                        (modes[m] == FVM_EXECUTION_JIT && fvm_jit_available() ?
                            stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
                    std::printf("stopAllMovieClips SWF%u profile=%d mode=%d modernRoot=%u %s\n",
                        versions[v],profiles[p],modes[m],order,pass ? "PASS" : "FAIL");
                    ok = pass && ok;
                    fvm_context_destroy(context);
                }
            }
        }
    }
    fvm_runtime_destroy(runtime);
    return ok ? 0 : 1;
}
