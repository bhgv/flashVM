/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF15/16 guest mip streaming with exact caller gates,
 * byte uploads, cube residency and deferred ATF publication.
 * RU: Гостевой streaming SWF15/16 с точным допуском вызывающего,
 * загрузкой байтов, готовностью куба и отложенной публикацией ATF.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/bound_method.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/stage.hpp"
#include "../src/avm2/stage3d_private.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/graphics_sampler.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "thread_port.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Stage3D streaming:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;


enum Closure
{
    Create = 1, /* Streamed 2D factory / Фабрика 2D. */
    Cube, /* Streamed cube factory / Фабрика куба. */
    Legacy, /* Historical factory / Прежняя фабрика. */
    Upload, /* 2D byte upload / Загрузка байтов. */
    UploadFace, /* Cube byte upload / Грань куба. */
    Atf, /* Compressed upload / Загрузка ATF. */
    Length, /* Method length / Длина метода. */
    CubeLength, /* Cube method length / Длина метода куба. */
    End /* Method count / Число методов. */
};


/* EN: Author eager closures without SWC/ASC assets, in each SWF version.
 * RU: Авторские замыкания без ресурсов SWC/ASC для каждой версии SWF. */
Bytes film(unsigned char version)
{
    const char *names[] = {"createTexture","createCubeTexture","uploadFromByteArray",
        "uploadCompressedTextureFromByteArray","length","create","cube","legacy",
        "upload","uploadFace","atf","lengthOf","cubeLength"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,sizeof(names)/sizeof(names[0])+1};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
    {
        avm2_test::string(abc,names[i]);
    }
    const unsigned char ns[] = {2,0x16,0,0,14};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i = 1; i < 14; ++i)
    {
        abc.push_back(7);
        abc.push_back(1);
        abc.push_back(i);
    }
    abc.push_back(End);
    const unsigned char counts[] = {0,3,3,2,3,4,3,1,1};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        abc.push_back(5+i);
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
    const unsigned char create[] = {0xd1,0x24,4,0x24,4,0xd2,0x27,0xd3,0x46,1,5,0x48};
    const unsigned char cube[] = {0xd1,0x24,4,0xd2,0x27,0xd3,0x46,2,4,0x48};
    const unsigned char legacy[] = {0xd1,0x24,4,0x24,4,0xd2,0x27,0x46,1,4,0x48};
    const unsigned char upload[] = {0xd1,0xd2,0x24,0,0xd3,0x4f,3,3,0x47};
    const unsigned char face[] = {0xd1,0xd2,0x24,0,0xd3,0x62,4,0x4f,3,4,0x47};
    const unsigned char atf[] = {0xd1,0xd2,0x24,0,0xd3,0x4f,4,3,0x47};
    const unsigned char length[] = {0xd1,0x66,1,0x66,5,0x48};
    const unsigned char cube_length[] = {0xd1,0x66,2,0x66,5,0x48};
    const unsigned char *code[] = {create,cube,legacy,upload,face,atf,length,cube_length};
    const size_t sizes[] = {sizeof(create),sizeof(cube),sizeof(legacy),sizeof(upload),
        sizeof(face),sizeof(atf),sizeof(length),sizeof(cube_length)};
    for (unsigned char i = 1; i < End; ++i)
    {
        avm2_test::body(abc,i,7,counts[i]+1,1,1,code[i-1],sizes[i-1]);
    }
    return avm2_test::movie(abc,0,false,version);
}


/* [GC:] EN: Invoke the actual rooted declaring movie closure and its caller gate.
 * RU: Вызвать настоящее удерживаемое замыкание фильма и его допуск. */
FVM_Result call(FVM_Object *clip, Closure method, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value callback = plan->entries[0].state.values[method], receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,callback.object,receiver,count,args,1024*1024,0,work,out);
}


/* EN: Check a guest exception and reset pending state for the next call.
 * RU: Проверить исключение гостя и очистить перед следующим вызовом. */
bool rejected(FVM_Context *context, FVM_Result result)
{
    return result == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK;
}


/* EN: Sample the real provider's current finest common mip.
 * RU: Выбрать лучший общий загруженный mip настоящего провайдера. */
FVM_Result sample(Stage3DDeviceLease &lease, FVM_GraphicsHandle token, float out[4])
{
    FVM_GraphicsSamplerState sampler;
    fvm_graphics_sampler_init(&sampler);
    return fvm_graphics_texture_sample_face(lease.device,token,0,0.5,0.5,0,&sampler,out);
}


/* EN: Write a BGRA source of an exact mip; source is owner-local test memory.
 * RU: Записать BGRA нужного mip; источник — локальная тестовая память. */
void rgba(ByteArray &bytes, unsigned int side, unsigned int lane)
{
    bytes.data.resize(static_cast<size_t>(side)*side*4U);
    for (size_t i = 0; i < bytes.data.size(); i += 4U)
    {
        bytes.data[i] = lane == 0 ? 255 : 0;
        bytes.data[i+1] = lane == 1 ? 255 : 0;
        bytes.data[i+2] = lane == 2 ? 255 : 0;
        bytes.data[i+3] = 255;
    }
}


/* [GC:] EN: Create and fill a streamed 2D texture or cube. Only common face
 * residency makes the threshold ready; finer uploads supersede the old mip.
 * RU: Создать и заполнить 2D либо куб; порог готов только для общей
 * загруженности граней, лучший уровень заменяет прежний. */
bool upload(FVM_Object *modern, FVM_Object *owner, bool cube)
{
    FVM_Context *context = owner->owner;
    FVM_Value args[4], texture, source, out;
    args[0] = fvm_movieclip_storage::object(owner);
    fvm_value_string(&args[1],"bgra");
    fvm_value_number(&args[2],1);
    CHECK(call(modern,cube ? Cube : Create,3,args,texture) == FVM_OK && texture.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope texture_root(context,texture.object);
    Stage3DDeviceLease *lease = context3d_live_lease(*owner);
    FVM_GraphicsHandle token;
    CHECK(lease && stage3d_texture_handle(context,lease,texture,token) == FVM_OK);
    float color[4] = {9,9,9,9};
    CHECK(sample(*lease,token,color) == FVM_INVALID_ARGUMENT && color[0] == 9);
    CHECK(new_byte_array(context,0,source) == FVM_OK);
    FVM_ObjectRootScope source_root(context,source.object);
    ByteArray *bytes = byte_array(context,source);
    CHECK(bytes);
    bytes->little = true;
    rgba(*bytes,2,2);
    args[0] = texture;
    args[1] = source;
    unsigned int faces = cube ? 6U : 1U;
    for (unsigned int face = 0; face < faces; ++face)
    {
        fvm_value_number(&args[2],cube ? face : 1);
        fvm_value_number(&args[3],1);
        CHECK(call(modern,cube ? UploadFace : Upload,cube ? 4 : 3,args,out) == FVM_OK);
        if (face+1 < faces)
        {
            CHECK(sample(*lease,token,color) == FVM_INVALID_ARGUMENT);
        }
    }
    CHECK(sample(*lease,token,color) == FVM_OK && color[0] == 1 && color[1] == 0 && color[3] == 1);
    rgba(*bytes,4,1);
    for (unsigned int face = 0; face < faces; ++face)
    {
        fvm_value_number(&args[2],cube ? face : 0);
        fvm_value_number(&args[3],0);
        CHECK(call(modern,cube ? UploadFace : Upload,cube ? 4 : 3,args,out) == FVM_OK);
    }
    CHECK(sample(*lease,token,color) == FVM_OK && color[0] == 0 && color[1] == 1 && color[3] == 1);
    CHECK(bytes->position == 0 && bytes->little);
    return true;
}


/* [GC:] EN: Decode legacy ATF synchronously/asynchronously into new compressed
 * texture. Readiness is false while queued, then true after owner publication.
 * RU: Декодировать старый ATF синхронно/асинхронно в сжатую текстуру.
 * Готовность false в очереди; true после публикации владельца. */
bool atf(FVM_Object *modern, FVM_Object *owner, bool async)
{
    const unsigned char data[] = {'A','T','F',0,0,21,3,2,2,1,0,0,8,0,248,0,0,0,0,0,0,0,0,0,0,0,0};
    FVM_Context *context = owner->owner;
    FVM_Value args[3], texture, source, out;
    args[0] = fvm_movieclip_storage::object(owner);
    fvm_value_string(&args[1],"compressed");
    fvm_value_number(&args[2],1);
    CHECK(call(modern,Create,3,args,texture) == FVM_OK);
    FVM_ObjectRootScope texture_root(context,texture.object);
    Stage3DDeviceLease *lease = context3d_live_lease(*owner);
    FVM_GraphicsHandle token;
    CHECK(lease && stage3d_texture_handle(context,lease,texture,token) == FVM_OK);
    float color[4];
    CHECK(sample(*lease,token,color) == FVM_INVALID_ARGUMENT && new_byte_array(context,0,source) == FVM_OK);
    FVM_ObjectRootScope source_root(context,source.object);
    ByteArray *bytes = byte_array(context,source);
    bytes->data.assign(data,data+sizeof(data));
    args[0] = texture;
    args[1] = source;
    fvm_value_boolean(&args[2],async);
    CHECK(call(modern,Atf,3,args,out) == FVM_OK);
    if (async)
    {
        CHECK(stage3d_atf_pending(*lease,token) && sample(*lease,token,color) == FVM_INVALID_ARGUMENT);
        bytes->data[0] = 0;
        CHECK(fvm_gc_collect(context,0) == FVM_OK);
        for (unsigned int i = 0; i < 5000 && stage3d_atf_pending(*lease,token); ++i)
        {
            CHECK(fvm_stage_prepare_render(context) == FVM_OK);
            fvm_port_thread_sleep_us(1000);
        }
        CHECK(!stage3d_atf_pending(*lease,token));
    }
    CHECK(sample(*lease,token,color) == FVM_OK && color[0] == 1 && color[1] == 0 && color[3] == 1);
    return true;
}


/* [GC:] EN: Mixed SWF15/16 owners and callers under AUTO/capped runtime.
 * RU: Смешанные владельцы и вызывающие SWF15/16 при AUTO/потолке. */
bool run(FVM_Context *context, unsigned char root_version, FVM_AVM2ApiProfile selection)
{
    Bytes root_image = film(root_version);
    Bytes child_image = film(root_version == 16 ? 15 : 16);
    FVM_Object *root = 0, *child = 0;
    CHECK(fvm_context_set_avm2_api_profile(context,selection) == FVM_OK);
    CHECK(fvm_load_memory(context,&root_image[0],root_image.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context,&root) == FVM_OK &&
        fvm_movieclip_advance(context,root,1) == FVM_OK);
    CHECK(fvm_movieclip_load_swf(context,&child_image[0],child_image.size(),"stream",&child) == FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1) == FVM_OK);
    FVM_Object *modern = root_version == 16 ? root : child;
    FVM_Object *old = root_version == 16 ? child : root;
    CHECK(fvm_stage3d_configure(context,1,0) == FVM_OK);
    FVM_Object *stage = 0;
    FVM_Value planes;
    CHECK(main_stage(context,true,stage) == FVM_OK && read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *plane = load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    FVM_Object *owner = load_object(plane,PlaneContext);
    CHECK(owner);
    FVM_ObjectRootScope retained(context,owner);
    const bool allowed = selection != FVM_AVM2_API_FP11_2;
    FVM_Value args[3], out;
    args[0] = fvm_movieclip_storage::object(owner);
    fvm_value_string(&args[1],"bgra");
    fvm_value_number(&args[2],1);
    CHECK(rejected(context,call(old,Create,3,args,out)) && rejected(context,call(old,Cube,3,args,out)));
    CHECK(call(old,Length,1,args,out) == FVM_OK && out.number == 4);
    CHECK(call(old,CubeLength,1,args,out) == FVM_OK && out.number == 3);
    CHECK(call(modern,Length,1,args,out) == FVM_OK && out.number == (allowed ? 5 : 4));
    CHECK(call(modern,CubeLength,1,args,out) == FVM_OK && out.number == (allowed ? 4 : 3));
    CHECK(call(old,Legacy,2,args,out) == FVM_OK && out.type == FVM_VALUE_OBJECT);
    if (allowed)
    {
        fvm_value_number(&args[2],-1);
        CHECK(rejected(context,call(modern,Create,3,args,out)));
        fvm_value_number(&args[2],3);
        CHECK(rejected(context,call(modern,Cube,3,args,out)));
        CHECK(upload(modern,owner,false) && upload(modern,owner,true) && atf(modern,owner,false) && atf(modern,owner,true));
    }
    else
    {
        CHECK(rejected(context,call(modern,Create,3,args,out)) && rejected(context,call(modern,Cube,3,args,out)));
    }
    return true;
}


/* EN: Test both engines and exact caller profiles, both root orders.
 * RU: Проверить оба движка и точные профили в двух порядках корня. */
bool engine(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const FVM_AVM2ApiProfile selections[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_2,FVM_AVM2_API_FP11_3};
    for (size_t i = 0; i < sizeof(selections)/sizeof(selections[0]); ++i)
    {
        for (unsigned char root = 15; root <= 16; ++root)
        {
            FVM_Context *context = 0;
            FVM_ExecutionStats stats;
            stats.struct_size = sizeof(stats);
            const bool ok = fvm_context_create(runtime,&context) == FVM_OK &&
                fvm_execution_set_mode(context,mode,0) == FVM_OK &&
                fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                run(context,root,selections[i]) && fvm_execution_get_stats(context,&stats) == FVM_OK &&
                (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                    stats.interpreter_entries && !stats.native_entries);
            fvm_context_destroy(context);
            if (!ok)
            {
                std::fprintf(stderr,"mode=%d root=%u selection=%d\n",mode,unsigned(root),selections[i]);
                return false;
            }
        }
    }
    return true;
}
}


/* EN: Execute actual AVM2 closure matrix and report JIT availability.
 * RU: Выполнить матрицу настоящих AVM2-замыканий и вывести доступность JIT. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK &&
        engine(runtime,FVM_EXECUTION_INTERPRETER) && (!fvm_jit_available() || engine(runtime,FVM_EXECUTION_JIT));
    fvm_runtime_destroy(runtime);
    std::printf("Stage3D SWF15/16 streaming, cube and sync/async ATF: %s (JIT %d)\n",ok ? "PASS" : "FAIL",fvm_jit_available() ? 1 : 0);
    return ok ? 0 : 1;
}
