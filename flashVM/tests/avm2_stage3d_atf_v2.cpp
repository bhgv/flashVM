/* Copyright (c) 2026 bhgv
 * [GC:] EN: Original SWF20/21/24/28/29 mixed-domain ATF v2/v3 upload regression.
 * RU: Авторская проверка ATF v2/v3 в смешанных доменах SWF20/21/24/28/29.
 */
#include "avm2_fixture.hpp"
#include "avm2_shared_native_fixture.hpp"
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
#include "flashvm/graphics_atf.h"
#include "flashvm/graphics_sampler.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "thread_port.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Stage3D ATF v2/v3:%d: %s\n",__LINE__,#x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;


enum Closure
{
    Create = 1, /* Streamed texture factory / Фабрика текстуры. */
    Upload,     /* Compressed upload / Загрузка ATF. */
    End         /* Method count / Число методов. */
};

const unsigned int Offset = 2; /* Absolute prefix before ATF / Префикс перед ATF. */


/* EN: Author both actual guest closures for each declaring version.
 * RU: Создать два настоящих гостевых замыкания каждой версии объявления. */
Bytes film(unsigned char version)
{
    const char *names[] = {"createTexture","uploadCompressedTextureFromByteArray","make","upload"};
    const unsigned char prefix[] = {16,0,46,0,0,0,0,5};
    Bytes abc(prefix,prefix+sizeof(prefix));
    for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
    {
        avm2_test::string(abc,names[i]);
    }
    const unsigned char ns[] = {2,0x16,0,0,5};
    abc.insert(abc.end(),ns,ns+sizeof(ns));
    for (unsigned char i = 1; i < 5; ++i)
    {
        abc.push_back(7);
        abc.push_back(1);
        abc.push_back(i);
    }
    abc.push_back(End);
    const unsigned char counts[] = {0,3,3};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        abc.push_back(2+i);
        abc.push_back(0);
        abc.push_back(i);
        abc.push_back(0);
        abc.push_back(0);
    }
    abc.push_back(End);
    const unsigned char init[] = {0xd0,0x30,0xd0,0x40,1,0x6d,1,0xd0,0x40,2,0x6d,2,0x47};
    avm2_test::body(abc,0,2,1,0,1,init,sizeof(init));
    const unsigned char create[] = {0xd1,0x24,4,0x24,4,0xd2,0x27,0xd3,0x46,1,5,0x48};
    const unsigned char upload[] = {0xd1,0xd2,0x24,Offset,0xd3,0x4f,2,3,0x47};
    avm2_test::body(abc,Create,6,4,1,1,create,sizeof(create));
    avm2_test::body(abc,Upload,4,4,1,1,upload,sizeof(upload));
    return avm2_test::movie(abc,0,false,version);
}


/* [GC:] EN: Invoke a rooted closure of the actual declaring SWF.
 * RU: Вызвать удерживаемое замыкание настоящего объявляющего SWF. */
FVM_Result call(FVM_Object *clip, Closure method, const FVM_Value args[3], FVM_Value &out)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    if (!plan || plan->entries.size() != 1 || plan->entries[0].state.values.size() != End)
    {
        return FVM_ERROR;
    }
    FVM_Value callback = plan->entries[0].state.values[method], receiver;
    fvm_value_undefined(&receiver);
    FVM_ExecutionWorkScope work(clip->owner);
    return invoke_function(clip->owner,callback.object,receiver,3,args,1024*1024,0,work,out);
}


/* EN: Compose one unsigned BE wire length at the counted output position.
 * RU: Записать длину BE по позиции в выходном массиве. */
void length(Bytes &out, size_t at, unsigned int width, size_t value)
{
    for (unsigned int i = 0; i < width; ++i)
    {
        out[at+width-1-i] = static_cast<unsigned char>(value >> (i*8U));
    }
}


/* EN: Generate raw ATF with three declared mips. Legacy has a full chain;
 * v2/v3 have base only, with an explicit empty tail and independent DXT data.
 * RU: Создать raw ATF с тремя mip. Старый — полная цепочка, v2/v3 —
 * только база с явным пустым хвостом и независимыми DXT-данными. */
Bytes wire(unsigned int version, bool alpha, unsigned int rgb565, bool etc2 = false)
{
    Bytes result(Offset,91);
    const unsigned int prefix = version ? 12U : 6U;
    const unsigned int field = version ? 4U : 3U;
    const unsigned int slots = version == 3U ? 4U : 3U;
    result.resize(Offset+prefix+4U,0);
    result[Offset] = 'A';
    result[Offset+1] = 'T';
    result[Offset+2] = 'F';
    if (version)
    {
        result[Offset+5] = 2;  // One present mip / Один уровень.
        result[Offset+6] = 255;
        result[Offset+7] = static_cast<unsigned char>(version);
    }
    result[Offset+prefix] = alpha ? 5 : 3;
    result[Offset+prefix+1] = 2;
    result[Offset+prefix+2] = 2;
    result[Offset+prefix+3] = 3;
    unsigned char block[16] = {};
    block[0] = 137;
    const unsigned int color = alpha ? 8U : 0U;
    block[color] = static_cast<unsigned char>(rgb565);
    block[color+1] = static_cast<unsigned char>(rgb565 >> 8U);
    if (etc2)
    {
        // Individual ETC2 mode, +2 modifier, constant EAC alpha with multiplier 0.
        // Режим ETC2 individual, поправка +2, постоянная альфа EAC с множителем 0.
        block[color] = block[color+1] = 0;
        block[color+2] = 255;
    }
    for (unsigned int mip = 0; mip < 3; ++mip)
    {
        for (unsigned int platform = 0; platform < slots; ++platform)
        {
            const unsigned int bytes = platform == (etc2 ? 3U : 0U) && (!version || !mip) ? (alpha ? 16U : 8U) : 0;
            const size_t at = result.size();
            result.resize(at+field);
            length(result,at,field,bytes);
            if (bytes)
            {
                result.insert(result.end(),block,block+bytes);
            }
        }
    }
    length(result,Offset+prefix-field,field,result.size()-Offset-prefix);
    result.push_back(0x55); // Outside declared span / Вне объявленного диапазона.
    return result;
}


/* EN: Update the local input contents while retaining its position and endian.
 * RU: Обновить локальный вход, сохранив position и endian. */
void replace(ByteArray &bytes, const Bytes &data)
{
    bytes.data.assign(data.begin(),data.end());
}


/* EN: Read all pixels of the provided mip, exact straight RGBA8.
 * RU: Прочитать все пиксели указанного mip, точный прямой RGBA8. */
bool pixels(Stage3DDeviceLease &lease, FVM_GraphicsHandle token, unsigned int mip,
    unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    unsigned char actual[64];
    const unsigned int side = 4U >> mip;
    const size_t size = side*side*4U;
    CHECK(fvm_graphics_texture_read(lease.device,token,0,mip,actual,size) == FVM_OK);
    for (size_t i = 0; i < size; i += 4)
    {
        CHECK(actual[i] == r && actual[i+1] == g && actual[i+2] == b && actual[i+3] == a);
    }
    return true;
}


/* EN: Reset expected AS3 exception before the next operation.
 * RU: Снять ожидаемое исключение AS3 перед следующим вызовом. */
bool rejected(FVM_Context *context, FVM_Result result)
{
    return result == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK;
}


/* [GC:] EN: Exercise both compressed logical formats on a streamed texture.
 * Reject extended data for an old/capped caller even with a newer root, preserve mips on
 * invalid input and async submission, then publish the captured range.
 * RU: Проверить оба формата на потоковой текстуре. Отказать старому/ограниченному
 * вызывающему; сохранить mip при ошибке и очереди; опубликовать снимок. */
bool transfer(FVM_Object *modern,FVM_Object *old,FVM_Object *owner,bool alpha,bool allowed,unsigned int version)
{
    FVM_Context *context = owner->owner;
    FVM_Value args[3],texture,source,out;
    args[0] = fvm_movieclip_storage::object(owner);
    fvm_value_string(&args[1],alpha ? "compressedAlpha" : "compressed");
    fvm_value_number(&args[2],1);
    CHECK(call(modern,Create,args,texture) == FVM_OK && texture.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope texture_root(context,texture.object);
    Stage3DDeviceLease *lease = context3d_live_lease(*owner);
    FVM_GraphicsHandle token;
    CHECK(lease && stage3d_texture_handle(context,lease,texture,token) == FVM_OK &&
        new_byte_array(context,0,source) == FVM_OK);
    FVM_ObjectRootScope source_root(context,source.object);
    ByteArray *bytes = byte_array(context,source);
    CHECK(bytes);
    bytes->position = 1;
    bytes->little = true;
    const unsigned char a = alpha ? 137 : 255;
    const Bytes legacy = wire(0,alpha,0xf800U), green = wire(version,alpha,0x07e0U);
    const bool etc2 = version == 3;
    const unsigned char low = etc2 ? 2 : 0;
    const Bytes blue = wire(version,alpha,0x001fU,etc2);
    FVM_GraphicsAtfInfo info;
    info.struct_size = sizeof(info);
    CHECK(fvm_graphics_atf_probe(&green[Offset],green.size()-Offset,&info) == FVM_OK && info.levels == 1);
    CHECK(fvm_graphics_atf_probe(&blue[Offset],blue.size()-Offset,&info) == FVM_OK && info.levels == 1);
    args[0] = texture;
    args[1] = source;
    fvm_value_boolean(&args[2],false);
    float sampled[4] = {9,9,9,9};
    FVM_GraphicsSamplerState sampler;
    fvm_graphics_sampler_init(&sampler);
    CHECK(fvm_graphics_texture_sample_face(lease->device,token,0,0.5,0.5,0,&sampler,sampled) == FVM_INVALID_ARGUMENT);
    replace(*bytes,legacy);
    CHECK(call(old,Upload,args,out) == FVM_OK && pixels(*lease,token,0,255,0,0,a) &&
        pixels(*lease,token,1,255,0,0,a) && pixels(*lease,token,2,255,0,0,a));
    replace(*bytes,green);
    CHECK(rejected(context,call(old,Upload,args,out)));
    fvm_value_boolean(&args[2],true);
    CHECK(rejected(context,call(old,Upload,args,out)) && !stage3d_atf_pending(*lease,token));
    fvm_value_boolean(&args[2],false);
    replace(*bytes,green);
    bytes->data[Offset+7] = 4;  // Unknown version / Неизвестная версия.
    CHECK(rejected(context,call(modern,Upload,args,out)));
    replace(*bytes,green);
    bytes->data[Offset+12] |= 128U;  // Extended cube not established / Новый куб не подтверждён.
    CHECK(rejected(context,call(modern,Upload,args,out)));
    replace(*bytes,green);
    bytes->data[Offset+11] += 2; // Oversized body / Завышенная длина.
    CHECK(rejected(context,call(modern,Upload,args,out)));
    replace(*bytes,green);
    bytes->read_end = Offset+7; // Marker but missing version / Нет байта версии.
    CHECK(rejected(context,call(modern,Upload,args,out)));
    bytes->read_end = static_cast<size_t>(-1);
    CHECK(pixels(*lease,token,0,255,0,0,a) && bytes->position == 1 && bytes->little);
    if (!allowed)
    {
        CHECK(rejected(context,call(modern,Upload,args,out)) && pixels(*lease,token,0,255,0,0,a));
        replace(*bytes,blue);
        fvm_value_boolean(&args[2],true);
        CHECK(rejected(context,call(modern,Upload,args,out)) && !stage3d_atf_pending(*lease,token) &&
            pixels(*lease,token,0,255,0,0,a));
        return true;
    }
    CHECK(call(modern,Upload,args,out) == FVM_OK && pixels(*lease,token,0,0,255,0,a) &&
        pixels(*lease,token,1,255,0,0,a) && pixels(*lease,token,2,255,0,0,a));
    replace(*bytes,blue);
    if (alpha)
    {
        CHECK(avm2_test::share_native_fixture(*bytes,byte_array_limit(context)));
    }
    fvm_value_boolean(&args[2],true);
    CHECK(call(modern,Upload,args,out) == FVM_OK && stage3d_atf_pending(*lease,token) &&
        pixels(*lease,token,0,0,255,0,a));
    CHECK(rejected(context,call(modern,Upload,args,out))); // One operation per texture.
    {
        ByteArrayWriteAccess access(*bytes);
        access.data()[Offset] = 0;  // Mutate after enqueue / Изменить после очереди.
    }
    CHECK(fvm_gc_collect(context,0) == FVM_OK);
    for (unsigned int i = 0; i < 5000 && stage3d_atf_pending(*lease,token); ++i)
    {
        CHECK(fvm_stage_prepare_render(context) == FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    CHECK(!stage3d_atf_pending(*lease,token) && pixels(*lease,token,0,low,low,255,a) &&
        pixels(*lease,token,1,255,0,0,a) && pixels(*lease,token,2,255,0,0,a));
    CHECK(bytes->position == 1 && bytes->little);
    CHECK(fvm_graphics_texture_sample_face(lease->device,token,0,0.5,0.5,0,&sampler,sampled) == FVM_OK && sampled[2] == 1);
    // Fresh streamed target: only publication makes it ready.
    // Новая потоковая цель: только публикация делает её готовой.
    FVM_Value fresh;
    args[0] = fvm_movieclip_storage::object(owner);
    fvm_value_string(&args[1],alpha ? "compressedAlpha" : "compressed");
    fvm_value_number(&args[2],1);
    CHECK(call(modern,Create,args,fresh) == FVM_OK);
    FVM_ObjectRootScope fresh_root(context,fresh.object);
    CHECK(stage3d_texture_handle(context,lease,fresh,token) == FVM_OK);
    {
        ByteArrayWriteAccess access(*bytes);
        access.data()[Offset] = 'A';
    }
    args[0] = fresh;
    args[1] = source;
    fvm_value_boolean(&args[2],alpha);
    CHECK(fvm_graphics_texture_sample_face(lease->device,token,0,0.5,0.5,0,&sampler,sampled) == FVM_INVALID_ARGUMENT);
    CHECK(call(modern,Upload,args,out) == FVM_OK);
    if (alpha)
    {
        CHECK(stage3d_atf_pending(*lease,token) &&
            fvm_graphics_texture_sample_face(lease->device,token,0,0.5,0.5,0,&sampler,sampled) == FVM_INVALID_ARGUMENT);
        for (unsigned int i = 0; i < 5000 && stage3d_atf_pending(*lease,token); ++i)
        {
            CHECK(fvm_stage_prepare_render(context) == FVM_OK);
            fvm_port_thread_sleep_us(1000);
        }
    }
    CHECK(!stage3d_atf_pending(*lease,token) &&
        fvm_graphics_texture_sample_face(lease->device,token,0,0.5,0.5,0,&sampler,sampled) == FVM_OK &&
        sampled[2] == 1 && pixels(*lease,token,0,low,low,255,a) &&
        pixels(*lease,token,1,0,0,0,0) && pixels(*lease,token,2,0,0,0,0));
    return true;
}


/* [GC:] EN: Keep an independent older/modern plan on one Stage.
 * RU: Удержать независимые старый/новый планы на одной Stage. */
bool run(FVM_Context *context,unsigned char recent,bool modern_root,FVM_AVM2ApiProfile selection)
{
    const Bytes root_image = film(modern_root ? recent : 20);
    const Bytes child_image = film(modern_root ? 20 : recent);
    FVM_Object *root = 0,*child = 0;
    CHECK(fvm_context_set_avm2_api_profile(context,selection) == FVM_OK &&
        fvm_load_memory(context,&root_image[0],root_image.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context,&root) == FVM_OK &&
        fvm_movieclip_advance(context,root,1) == FVM_OK &&
        fvm_movieclip_load_swf(context,&child_image[0],child_image.size(),"atf-v2",&child) == FVM_OK);
    FVM_ObjectRootScope child_root(context,child);
    CHECK(fvm_movieclip_advance(context,child,1) == FVM_OK && fvm_stage3d_configure(context,1,0) == FVM_OK);
    FVM_Object *stage = 0;
    FVM_Value planes;
    CHECK(main_stage(context,true,stage) == FVM_OK && read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *plane = load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    FVM_Object *owner = load_object(plane,PlaneContext);
    CHECK(owner);
    FVM_ObjectRootScope retained(context,owner);
    FVM_Object *modern = modern_root ? root : child;
    FVM_Object *old = modern_root ? child : root;
    const bool allowed = selection != FVM_AVM2_API_FP11_7;
    const bool v3 = recent >= 29 && (selection == FVM_AVM2_API_AUTO || selection >= FVM_AVM2_API_FP18);
    return transfer(modern,old,owner,false,allowed,2) && transfer(modern,old,owner,true,allowed,2) &&
        transfer(modern,old,owner,false,v3,3) && transfer(modern,old,owner,true,v3,3);
}


/* EN: Cross SWF21 and SWF29 boundaries, both orders and modes.
 * RU: Проверить границы SWF21 и SWF29, оба порядка и режима. */
bool engine(FVM_Runtime *runtime,FVM_ExecutionMode mode)
{
    const FVM_AVM2ApiProfile selections[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_7,
        FVM_AVM2_API_FP11_8,FVM_AVM2_API_FP13,FVM_AVM2_API_FP17,FVM_AVM2_API_FP18};
    const unsigned char versions[] = {21,24,28,29};
    for (size_t v = 0; v < sizeof(versions); ++v)
    {
        for (size_t i = 0; i < sizeof(selections)/sizeof(selections[0]); ++i)
        {
            for (unsigned int order = 0; order < 2; ++order)
            {
                FVM_Context *context = 0;
                FVM_ExecutionStats stats;
                stats.struct_size = sizeof(stats);
                const bool ok = fvm_context_create(runtime,&context) == FVM_OK &&
                    fvm_execution_set_mode(context,mode,0) == FVM_OK &&
                    fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                    run(context,versions[v],order != 0,selections[i]) &&
                    fvm_execution_get_stats(context,&stats) == FVM_OK &&
                    (mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
                        stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
                fvm_context_destroy(context);
                if (!ok)
                {
                    std::fprintf(stderr,"ATF v2/v3 SWF%u order=%u profile=%d mode=%d\n",
                        unsigned(versions[v]),order,selections[i],mode);
                    return false;
                }
            }
        }
    }
    return true;
}
}


/* EN: Run original ABC cases in both execution modes.
 * RU: Выполнить оригинальные случаи ABC обоими движками. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    const bool ok = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK &&
        engine(runtime,FVM_EXECUTION_INTERPRETER) && engine(runtime,FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        std::printf("ATF v2/v3 SWF20/21/24/28/29: sync/async, shared snapshot, tail and caller gates PASS (JIT %d)\n",fvm_jit_available());
    }
    return ok ? 0 : 1;
}
