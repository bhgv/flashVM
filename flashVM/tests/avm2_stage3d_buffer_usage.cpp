/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original mixed-domain ABC regressions for FP12 buffer usage.
 * RU: Авторские проверки ABC смешанных доменов для bufferUsage FP12.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/avm2/stage3d_private.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/capi/graphics_device_internal.h"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"BufferUsage:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace avm2_test;
using namespace fvm_avm2;
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;


enum Closure
{
    Resolve = 1, /* Static class lookup / Статический поиск. */
    DynamicResolve, /* Reflective lookup / Поиск по имени. */
    StaticDraw, /* STATIC_DRAW read / Чтение. */
    DynamicDraw, /* DYNAMIC_DRAW read / Чтение. */
    Has, /* Fixed-property check / Проверка свойства. */
    In, /* Membership / Наличие. */
    Enumerable, /* Enumeration property / Перечисление. */
    Write, /* Attempt to modify constant / Попытка записи. */
    Vertex, /* Explicit usage / Явная подсказка. */
    Index, /* Explicit usage / Явная подсказка. */
    OldVertex, /* Legacy arity / Прежняя арность. */
    OldIndex, /* Legacy arity / Прежняя арность. */
    VertexLength, /* Bound length / Длина. */
    IndexLength, /* Bound length / Длина. */
    BindVertex, /* Borrowed native function / Связанная функция. */
    InvokeVertex, /* Invoke borrowed function / Вызов связанной. */
    Upload, /* Guest Vector upload / Загрузка Vector. */
    Dispose, /* Dispose buffer / Удалить буфер. */
    End /* Method count / Число методов. */
};


/* EN: Assemble in-memory original guest closures with numbered multinames.
 * RU: Собрать собственные гостевые замыкания с номерами multiname в памяти. */
Bytes film(unsigned char version,bool static_allowed)
{
    const char *names[] = {"flash.display3D","Context3DBufferUsage","STATIC_DRAW","DYNAMIC_DRAW",
        "hasOwnProperty","propertyIsEnumerable","createVertexBuffer","createIndexBuffer","length",
        "uploadFromVector","dispose","flash.utils","getDefinitionByName","flash.display3D::Context3DBufferUsage",
        "resolve","dynamicResolve","staticDraw","dynamicDraw","has","inMember","enumerable","write",
        "vertex","index","oldVertex","oldIndex","vertexLength","indexLength","bindVertex","invokeVertex",
        "upload","disposeBuffer"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,33};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i = 0; i < sizeof(names)/sizeof(*names); ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char ns[] = {4,0x16,0,0x16,1,0x16,12,0,33};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i = 1; i < 33; ++i)
    {
        const unsigned char multiname[] = {7,static_cast<unsigned char>(i == 2 && static_allowed ? 2 : i == 13 ? 3 : 1),i};
        abc.insert(abc.end(),multiname,multiname+sizeof(multiname));
    }
    abc.push_back(End);
    const unsigned char counts[] = {0,0,0,1,1,2,2,2,2,4,3,3,2,1,1,1,4,4,1};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        const unsigned char trait[] = {static_cast<unsigned char>(14+i),0,i,0,0};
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
    const unsigned char dynamic_resolve[] = {0x5d,13,0x2c,14,0x46,13,1,0x48};
    const unsigned char static_draw[] = {0xd1,0x66,3,0x48};
    const unsigned char dynamic_draw[] = {0xd1,0x66,4,0x48};
    const unsigned char has[] = {0xd1,0xd2,0x46,5,1,0x48};
    const unsigned char in[] = {0xd2,0xd1,0xb4,0x48};
    const unsigned char enumerable[] = {0xd1,0xd2,0x46,6,1,0x48};
    const unsigned char write[] = {0xd1,0xd2,0x61,4,0x47};
    const unsigned char vertex[] = {0xd1,0xd2,0xd3,0x62,4,0x46,7,3,0x48};
    const unsigned char index[] = {0xd1,0xd2,0xd3,0x46,8,2,0x48};
    const unsigned char old_vertex[] = {0xd1,0xd2,0xd3,0x46,7,2,0x48};
    const unsigned char old_index[] = {0xd1,0xd2,0x46,8,1,0x48};
    const unsigned char vertex_length[] = {0xd1,0x66,7,0x66,9,0x48};
    const unsigned char index_length[] = {0xd1,0x66,8,0x66,9,0x48};
    const unsigned char bind_vertex[] = {0xd1,0x66,7,0x48};
    const unsigned char invoke_vertex[] = {0xd1,0x20,0xd2,0xd3,0x62,4,0x41,3,0x48};
    const unsigned char upload[] = {0xd1,0xd2,0xd3,0x62,4,0x4f,10,3,0x47};
    const unsigned char dispose[] = {0xd1,0x4f,11,0,0x47};
    const unsigned char *code[] = {static_allowed ? resolve : dynamic_resolve,dynamic_resolve,static_draw,dynamic_draw,has,in,enumerable,write,
        vertex,index,old_vertex,old_index,vertex_length,index_length,bind_vertex,invoke_vertex,upload,dispose};
    const size_t sizes[] = {static_allowed ? sizeof(resolve) : sizeof(dynamic_resolve),sizeof(dynamic_resolve),sizeof(static_draw),sizeof(dynamic_draw),
        sizeof(has),sizeof(in),sizeof(enumerable),sizeof(write),sizeof(vertex),sizeof(index),sizeof(old_vertex),
        sizeof(old_index),sizeof(vertex_length),sizeof(index_length),sizeof(bind_vertex),sizeof(invoke_vertex),
        sizeof(upload),sizeof(dispose)};
    for (unsigned char i = 1; i < End; ++i)
    {
        body(abc,i,5,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return movie(abc,0,false,version);
}


/* [GC:] EN: Call an actual closure from the supplied declaring movie.
 * RU: Вызвать настоящее замыкание из заданного фильма объявления. */
FVM_Result call(FVM_Object *clip, Closure method, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *p = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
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


/* EN: Check error identity; only hidden native reads allow missing status.
 * RU: Проверить код ошибки; статус отсутствия допускается только для скрытых чтений. */
bool fault(FVM_Context *context, FVM_Result result, int expected = -1)
{
    if (expected < 0 && (result == FVM_NOT_FOUND || result == FVM_UNSUPPORTED))
    {
        return true;
    }
    FVM_Value exception,id;
    CHECK(result == FVM_EXCEPTION && fvm_exception_get(context,&exception) == FVM_OK);
    if (expected >= 0)
    {
        CHECK(fvm_object_get(context,exception.object,"errorID",&id) == FVM_OK &&
            id.type == FVM_VALUE_NUMBER && id.number == expected);
    }
    return fvm_exception_clear(context) == FVM_OK;
}


/* [GC:] EN: Compare static and dynamic name resolution and borrowed traits.
 * RU: Сравнить статическое разрешение, поиск по имени и заимствованные трейты. */
bool reflection(FVM_Object *modern,FVM_Object *old,bool allowed)
{
    FVM_Context *context = modern->owner;
    FVM_Value klass,out,args[2];
    CHECK(fault(context,call(old,Resolve,0,0,out)) && fault(context,call(old,DynamicResolve,0,0,out)));
    if (!allowed)
    {
        return fault(context,call(modern,Resolve,0,0,out)) && fault(context,call(modern,DynamicResolve,0,0,out));
    }
    CHECK(call(modern,Resolve,0,0,klass) == FVM_OK && klass.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope root(context,klass.object);
    CHECK(call(modern,DynamicResolve,0,0,out) == FVM_OK && out.object == klass.object);
    CHECK(call(modern,StaticDraw,1,&klass,out) == FVM_OK && load_name(out,"staticDraw"));
    CHECK(call(modern,DynamicDraw,1,&klass,out) == FVM_OK && load_name(out,"dynamicDraw"));
    CHECK(fault(context,call(old,StaticDraw,1,&klass,out)) && fault(context,call(old,DynamicDraw,1,&klass,out)));
    args[0] = klass;
    const char *keys[] = {"STATIC_DRAW","DYNAMIC_DRAW","MISSING"};
    for (size_t i = 0; i < sizeof(keys)/sizeof(*keys); ++i)
    {
        fvm_value_string(&args[1],keys[i]);
        CHECK(call(old,Has,2,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
        CHECK(call(old,In,2,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
        CHECK(call(modern,Has,2,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && bool(out.boolean) == (i < 2));
        CHECK(call(modern,In,2,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && bool(out.boolean) == (i < 2));
        CHECK(call(modern,Enumerable,2,args,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
    }
    fvm_value_string(&args[1],"bad");
    CHECK(fault(context,call(modern,Write,2,args,out),1074));
    CHECK(fault(context,call(old,Write,2,args,out),1056));
    return call(modern,DynamicDraw,1,&klass,out) == FVM_OK && load_name(out,"dynamicDraw");
}


/* [GC:] EN: Verify hint, real vector writes and lifetime of one fresh buffer.
 * RU: Проверить подсказку, реальные записи Vector и время жизни нового буфера. */
bool buffer(FVM_Object *clip,FVM_GraphicsDevice *device,const FVM_Value &created,bool vertex,
    FVM_GraphicsBufferUsage expected)
{
    CHECK(created.type == FVM_VALUE_OBJECT && created.object);
    FVM_Context *context = clip->owner;
    FVM_ObjectRootScope root(context,created.object);
    const FVM_GraphicsHandle token = {device,device->next_token};
    FVM_GraphicsBufferInfo info;
    info.struct_size = sizeof(info);
    FVM_GraphicsBufferUsage usage;
    CHECK(fvm_graphics_buffer_usage(device,token,&usage) == FVM_OK && usage == expected);
    CHECK(fvm_graphics_buffer_info(device,token,&info) == FVM_OK && info.elements == 3 &&
        info.kind == (vertex ? FVM_GRAPHICS_BUFFER_VERTEX_F32 : FVM_GRAPHICS_BUFFER_INDEX_U16) &&
        info.components == (vertex ? 2U : 1U));
    FVM_Value vec,out,args[4];
    CHECK(new_vector(context,vertex ? VectorNumberType : VectorUIntType,info.components,false,vec) == FVM_OK);
    FVM_ObjectRootScope vector_root(context,vec.object);
    VectorValue *v = vector_value(context,vec);
    CHECK(v);
    args[0] = created;
    args[1] = vec;
    args[2] = number(1);
    args[3] = number(1);
    const unsigned char first_vertex[] = {0,0,128,63,0,0,0,64};
    const unsigned char next_vertex[] = {0,0,128,64,0,0,160,64};
    const unsigned char first_index[] = {1,0};
    const unsigned char next_index[] = {4,0};
    unsigned char actual[8];
    for (unsigned int pass = 0; pass < 2; ++pass)
    {
        for (size_t i = 0; i < info.components; ++i)
        {
            v->elements.set(i, number((pass ? 4 : 1)+i));
        }
        CHECK(call(clip,Upload,4,args,out) == FVM_OK && fvm_gc_collect(context,0) == FVM_OK);
        CHECK(fvm_graphics_buffer_read_elements(device,token,1,1,actual,info.stride) == FVM_OK &&
            !std::memcmp(actual,vertex ? (pass ? next_vertex : first_vertex) : (pass ? next_index : first_index),info.stride));
        CHECK(fvm_graphics_buffer_usage(device,token,&usage) == FVM_OK && usage == expected);
    }
    CHECK(call(clip,Dispose,1,&created,out) == FVM_OK && fvm_graphics_buffer_usage(device,token,&usage) == FVM_INVALID_ARGUMENT);
    return true;
}


/* [GC:] EN: Exercise both factory arities and reject old cross-domain invocation.
 * RU: Проверить обе арности фабрик и отказ старому междоменному вызову. */
bool factories(FVM_Object *modern,FVM_Object *old,FVM_Object *handle,bool allowed)
{
    FVM_Context *context = modern->owner;
    FVM_GraphicsDevice *device = context3d_live(*handle);
    CHECK(device);
    FVM_Value args[4],out,bound;
    args[0] = object(handle);
    args[1] = number(3);
    args[2] = number(2);
    fvm_value_string(&args[3],"dynamicDraw");
    CHECK(call(old,VertexLength,1,args,out) == FVM_OK && out.number == 2);
    CHECK(call(old,IndexLength,1,args,out) == FVM_OK && out.number == 1);
    CHECK(call(modern,VertexLength,1,args,out) == FVM_OK && out.number == (allowed ? 3 : 2));
    CHECK(call(modern,IndexLength,1,args,out) == FVM_OK && out.number == (allowed ? 2 : 1));
    CHECK(call(old,OldVertex,3,args,out) == FVM_OK && buffer(old,device,out,true,FVM_GRAPHICS_BUFFER_STATIC_DRAW));
    CHECK(call(modern,OldIndex,2,args,out) == FVM_OK && buffer(modern,device,out,false,FVM_GRAPHICS_BUFFER_STATIC_DRAW));
    const unsigned long token = device->next_token;
    CHECK(fault(context,call(old,Vertex,4,args,out),1063));
    fvm_value_string(&args[2],"dynamicDraw");
    CHECK(fault(context,call(old,Index,3,args,out),1063));
    CHECK(device->next_token == token && !device->info.buffers);
    args[2] = number(2);
    if (!allowed)
    {
        return fault(context,call(modern,Vertex,4,args,out),1063);
    }
    CHECK(call(modern,Vertex,4,args,out) == FVM_OK && buffer(modern,device,out,true,FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW));
    fvm_value_string(&args[2],"staticDraw");
    CHECK(call(modern,Index,3,args,out) == FVM_OK && buffer(modern,device,out,false,FVM_GRAPHICS_BUFFER_STATIC_DRAW));
    fvm_value_string(&args[2],"dynamicDraw");
    CHECK(call(modern,Index,3,args,out) == FVM_OK && buffer(modern,device,out,false,FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW));
    args[2] = number(2);
    fvm_value_string(&args[3],"staticDraw");
    CHECK(call(modern,Vertex,4,args,out) == FVM_OK && buffer(modern,device,out,true,FVM_GRAPHICS_BUFFER_STATIC_DRAW));
    const unsigned long last = device->next_token;
    fvm_value_string(&args[3],"DynamicDraw");
    CHECK(fault(context,call(modern,Vertex,4,args,out),2008));
    args[3] = object(0);
    CHECK(fault(context,call(modern,Vertex,4,args,out),2008));
    CHECK(device->next_token == last && !device->info.buffers && !device->info.used_bytes);
    CHECK(call(modern,BindVertex,1,args,bound) == FVM_OK && bound.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope bound_root(context,bound.object);
    args[0] = bound;
    fvm_value_string(&args[3],"dynamicDraw");
    CHECK(fault(context,call(old,InvokeVertex,4,args,out),1063));
    CHECK(call(modern,InvokeVertex,4,args,out) == FVM_OK &&
        buffer(modern,device,out,true,FVM_GRAPHICS_BUFFER_DYNAMIC_DRAW));
    return !device->info.buffers && !device->info.used_bytes;
}


/* [GC:] EN: Instantiate real SWF22 and SWF22–24 domains in either root order.
 * RU: Создать настоящие домены SWF22 и SWF22–24 в любом порядке корня. */
bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile selection)
{
    const bool allowed = recent >= 23 && selection != FVM_AVM2_API_FP11_9;
    const Bytes probe = film(22,true);
    const Bytes main = film(modern_root ? recent : 22,modern_root && allowed);
    const Bytes sub = film(modern_root ? 22 : recent,!modern_root && allowed);
    FVM_Object *root = 0,*child = 0,*stage = 0;
    CHECK(fvm_context_set_avm2_api_profile(context,selection) == FVM_OK);
    CHECK(fvm_load_memory(context,&probe[0],probe.size()) == FVM_UNSUPPORTED);
    CHECK(fvm_load_memory(context,&main[0],main.size()) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK);
    CHECK(fvm_swf_root(context,&root) == FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1) == FVM_OK);
    CHECK(fvm_movieclip_load_swf(context,&sub[0],sub.size(),"buffers",&child) == FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1) == FVM_OK && fvm_stage3d_configure(context,1,0) == FVM_OK);
    FVM_Value planes;
    CHECK(main_stage(context,true,stage) == FVM_OK && read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *plane = load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    FVM_Object *handle = load_object(plane,PlaneContext);
    CHECK(handle);
    FVM_Object *modern = modern_root ? root : child,*old = modern_root ? child : root;
    return reflection(modern,old,allowed) && factories(modern,old,handle,allowed);
}
}


/* EN: Run both engines with real SWF versions, host ceilings and root orders.
 * RU: Выполнить оба движка с настоящими версиями SWF, потолками и порядками корней. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config,&runtime) != FVM_OK)
    {
        return 1;
    }
    const FVM_AVM2ApiProfile caps[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_9,FVM_AVM2_API_FP12,FVM_AVM2_API_FP13};
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER,FVM_EXECUTION_JIT};
    bool ok = true;
    for (unsigned char v = 22; v <= 24; ++v)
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
                    std::printf("BufferUsage SWF%u profile=%d mode=%d modernRoot=%u %s\n",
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
