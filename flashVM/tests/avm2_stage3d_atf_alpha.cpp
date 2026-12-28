/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise FP11.4 alpha ATF using original ABC closures in mixed domains.
 * RU: Проверить ATF с альфой FP11.4 собственными ABC-замыканиями смешанных доменов.
 */
#include "avm2_fixture.hpp"
#include "avm2_shared_native_fixture.hpp"
#include "../src/avm2/abc_ids.h"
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
#include "flashvm/graphics_texture.h"
#include "flashvm/stage.h"
#include "flashvm/stage3d.h"
#include "thread_port.h"
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "AVM2 ATF alpha:%d: %s\n", __LINE__, #x); return false; } } while (0)

namespace
{
using namespace fvm_avm2;
using avm2_test::Bytes;

const unsigned char Block[16] = {137,0,0,0,0,0,0,0,0,248,0,0,0,0,0,0}; /* BC3 red, alpha 137 / Красный, альфа 137. */
const unsigned char Opaque[8] = {0,248,0,0,0,0,0,0}; /* BC1 red / Красный. */
enum Closure
{
    Read = 1, /* Read the versioned static name. / Читать версионное имя. */
    Has,      /* hasOwnProperty / Проверка собственного свойства. */
    In,       /* in / Проверка наличия. */
    Write,    /* Set constant / Попытка записи. */
    Create,   /* Factory string argument / Строковый аргумент фабрики. */
    Cube,     /* Cube factory / Фабрика куба. */
    Upload,   /* Absolute offset upload / Загрузка по смещению. */
    Listener, /* Trace Event.type after publication / Вывод типа события. */
    End       /* Sentinel / Конец. */
};


/* EN: Assemble legacy ATF with one counted mip, prefix and trailing byte.
 * RU: Собрать старый ATF с одним уровнем, префиксом и хвостовым байтом. */
Bytes atf(bool alpha, bool cube)
{
    const unsigned int faces = cube ? 6 : 1;
    const unsigned int block = alpha ? sizeof(Block) : sizeof(Opaque);
    const unsigned int length = 4 + faces * (9 + block);
    const unsigned char header[] = {99,88,'A','T','F',0,0,
        static_cast<unsigned char>(length),static_cast<unsigned char>((cube ? 128 : 0) | (alpha ? 5 : 3)),1,1,1};
    Bytes result(header,header+sizeof(header));
    for (unsigned int face = 0; face < faces; ++face)
    {
        result.push_back(0);
        result.push_back(0);
        result.push_back(static_cast<unsigned char>(block));
        const unsigned char *data = alpha ? Block : Opaque;
        result.insert(result.end(), data, data+block);
        result.insert(result.end(),6,0);
    }
    result.push_back(0x55);
    return result;
}


/* EN: Generate named script slots owning real closures, no patched SWF header or ASC.
 * RU: Создать именованные слоты сценария с настоящими замыканиями, без ASC. */
Bytes film(unsigned char version)
{
    using avm2_test::string;
    using avm2_test::body;
    const unsigned char prefix[] = {16,0,46,0,0,0,0,19};
    Bytes abc(prefix,prefix+sizeof(prefix));
    const char *names[] = {"flash.display3D","Context3DTextureFormat","COMPRESSED_ALPHA","hasOwnProperty",
        "createTexture","createCubeTexture","uploadCompressedTextureFromByteArray","trace","type",
        "readAlpha","hasAlpha","inAlpha","writeAlpha","create","cube","upload","listener","x"};
    for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
    {
        string(abc,names[i]);
    }
    const unsigned char namespaces[] = {3,0x16,0,0x16,1,0,17};
    abc.insert(abc.end(),namespaces,namespaces+sizeof(namespaces));
    // QName 1: qualified class; names 2..16: public slots/methods. / Квалифицированный класс и открытые имена.
    for (unsigned char i = 1; i < 17; ++i)
    {
        abc.push_back(7);
        abc.push_back(i == 1 ? 2 : 1);
        abc.push_back(i+1);
    }
    abc.push_back(End); // Method count / Число методов.
    const unsigned char counts[] = {0,0,0,0,0,3,3,3,1};
    for (size_t i = 0; i < End; ++i)
    {
        abc.push_back(counts[i]);
        abc.insert(abc.end(),counts[i]+3,0);
    }
    const unsigned char script[] = {0,0,1,0,End-1};
    abc.insert(abc.end(),script,script+sizeof(script));
    for (unsigned char i = 1; i < End; ++i)
    {
        abc.push_back(8+i); // QName for slot / QName слота.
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
    const unsigned char read[] = {0x60,1,0x66,2,0x48}; // return Context3DTextureFormat.COMPRESSED_ALPHA
    const unsigned char has[] = {0x60,1,0x2c,3,0x46,3,1,0x48}; // hasOwnProperty("COMPRESSED_ALPHA")
    const unsigned char in[] = {0x2c,3,0x60,1,0xb4,0x48}; // "COMPRESSED_ALPHA" in class
    const unsigned char write[] = {0x60,1,0x2c,18,0x61,2,0x47};
    const unsigned char create[] = {0xd1,0x24,2,0x24,2,0xd2,0xd3,0x46,4,4,0x48};
    const unsigned char cube[] = {0xd1,0x24,2,0xd2,0xd3,0x46,5,3,0x48};
    const unsigned char upload[] = {0xd1,0xd2,0x24,2,0xd3,0x4f,6,3,0x47};
    const unsigned char listener[] = {0x5d,7,0xd1,0x66,8,0x4f,7,1,0x47};
    body(abc,Read,1,1,1,1,read,sizeof(read));
    body(abc,Has,2,1,1,1,has,sizeof(has));
    body(abc,In,2,1,1,1,in,sizeof(in));
    body(abc,Write,2,1,1,1,write,sizeof(write));
    body(abc,Create,5,4,1,1,create,sizeof(create));
    body(abc,Cube,4,4,1,1,cube,sizeof(cube));
    body(abc,Upload,4,4,1,1,upload,sizeof(upload));
    body(abc,Listener,2,2,1,1,listener,sizeof(listener));
    return avm2_test::movie(abc,0,false,version);
}


/* [GC:] EN: Run an actual closure of the rooted declaring movie.
 * RU: Запустить настоящее замыкание удерживаемого объявляющего фильма. */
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


/* EN: Read base level for every face, checking exact alpha and color.
 * RU: Прочитать базовый уровень каждой грани, сверить точные цвет и альфу. */
bool pixels(Stage3DDeviceLease &lease, FVM_GraphicsHandle token, unsigned int faces, bool loaded)
{
    unsigned char rgba[16] = {};
    for (unsigned int face = 0; face < faces; ++face)
    {
        CHECK(fvm_graphics_texture_read(lease.device,token,face,0,rgba,sizeof(rgba)) == FVM_OK);
        for (size_t i = 0; i < sizeof(rgba); i += 4)
        {
            CHECK(rgba[i] == (loaded ? 255 : 0) && !rgba[i+1] && !rgba[i+2] &&
                rgba[i+3] == (loaded ? 137 : 0));
        }
    }
    return true;
}


struct Notice
{
    Stage3DDeviceLease *lease; /* Borrowed rooted owner / Удерживаемый владелец. */
    FVM_GraphicsHandle token; /* Expected published texture / Ожидаемая текстура. */
    unsigned int faces;      /* Face count / Число граней. */
    unsigned int ready;      /* Event count / Число событий. */
};


/* [GC:] EN: Observe a genuine ABC listener's trace after atomic publication.
 * RU: Наблюдать trace настоящего ABC-слушателя после атомарной публикации. */
FVM_Result observed(FVM_Context *, FVM_Object *, unsigned int argc, const FVM_Value *args,
    FVM_Value *, void *data)
{
    Notice &notice = *static_cast<Notice *>(data);
    if (argc != 1 || !load_name(args[0],"textureReady") ||
        stage3d_atf_pending(*notice.lease,notice.token) ||
        !pixels(*notice.lease,notice.token,notice.faces,true))
    {
        return FVM_ERROR;
    }
    ++notice.ready;
    return FVM_OK;
}


/* [GC:] EN: Register the declaring domain's real listener on a rooted texture.
 * RU: Зарегистрировать настоящее замыкание объявляющего домена на текстуре. */
bool listen(FVM_Object *clip, FVM_Object *texture)
{
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    FVM_Object *table = 0;
    CHECK(plan && event_table(*texture,true,table) == FVM_OK);
    FVM_Value args[2], method, out;
    args[1] = plan->entries[0].state.values[Listener];
    fvm_value_string(&args[0],"textureReady");
    fvm_value_string(&method,"addEventListener");
    CHECK(loader_listeners(*texture,table,method,2,args,out) == FVM_OK);
    return true;
}


/* EN: Poll the frame boundary until the guest callback sees publication.
 * RU: Опросить границу кадра до наблюдения публикации callback гостя. */
bool drain(FVM_Context *context, Notice &notice)
{
    for (unsigned int i = 0; i < 5000 && !notice.ready; ++i)
    {
        CHECK(fvm_stage_prepare_render(context) == FVM_OK);
        fvm_port_thread_sleep_us(1000);
    }
    CHECK(notice.ready == 1);
    CHECK(fvm_stage_prepare_render(context) == FVM_OK && notice.ready == 1);
    return true;
}


/* [GC:] EN: Probe real constant reads and both reflection paths for a version.
 * RU: Проверить чтение константы и оба вида рефлексии для версии. */
bool profile(FVM_Object *clip, bool allowed)
{
    FVM_Value out;
    fvm_value_undefined(&out);
    const FVM_Result has = call(clip,Has,0,0,out);
    CHECK(has == FVM_OK && out.type == FVM_VALUE_BOOLEAN && bool(out.boolean) == allowed);
    CHECK(call(clip,In,0,0,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN &&
        bool(out.boolean) == allowed);
    const FVM_Result read = call(clip,Read,0,0,out);
    if (allowed)
    {
        CHECK(read == FVM_OK && load_name(out,"compressedAlpha"));
        CHECK(call(clip,Write,0,0,out) == FVM_EXCEPTION &&
            fvm_exception_clear(clip->owner) == FVM_OK);
        CHECK(call(clip,Read,0,0,out) == FVM_OK && load_name(out,"compressedAlpha"));
    }
    else
    {
        CHECK(read == FVM_EXCEPTION && fvm_exception_clear(clip->owner) == FVM_OK);
        CHECK(call(clip,Write,0,0,out) == FVM_EXCEPTION && fvm_exception_clear(clip->owner) == FVM_OK);
        CHECK(call(clip,In,0,0,out) == FVM_OK && out.type == FVM_VALUE_BOOLEAN && !out.boolean);
    }
    return true;
}


/* [GC:] EN: Drive sync and async uploads from SWF17; older caller is denied
 * on the very same texture. Failed upload must not publish or alter ByteArray.
 * RU: Загрузить из SWF17 синхронно и асинхронно; прежний фильм получает
 * отказ на той же текстуре. Отказ не публикует и не меняет ByteArray. */
bool transfer(FVM_Object *modern, FVM_Object *old, FVM_Object *owner, bool cube)
{
    FVM_Context *context = owner->owner;
    FVM_Value args[3], texture, source, out;
    args[0] = fvm_movieclip_storage::object(owner);
    fvm_value_string(&args[1],"compressedAlpha");
    fvm_value_boolean(&args[2],true);
    CHECK(call(modern,cube ? Cube : Create,3,args,out) == FVM_EXCEPTION &&
        fvm_exception_clear(context) == FVM_OK);
    fvm_value_boolean(&args[2],false);
    CHECK(call(old,cube ? Cube : Create,3,args,out) == FVM_EXCEPTION &&
        fvm_exception_clear(context) == FVM_OK);
    CHECK(call(modern,cube ? Cube : Create,3,args,texture) == FVM_OK && texture.type == FVM_VALUE_OBJECT);
    FVM_ObjectRootScope texture_root(context,texture.object);
    Stage3DDeviceLease *lease = context3d_live_lease(*owner);
    FVM_GraphicsHandle token;
    FVM_GraphicsTextureEncoding encoding;
    const unsigned int faces = cube ? 6 : 1;
    CHECK(lease && stage3d_texture_handle(context,lease,texture,token) == FVM_OK &&
        fvm_graphics_texture_encoding(lease->device,token,&encoding) == FVM_OK &&
        encoding == FVM_GRAPHICS_TEXTURE_DXT5 && pixels(*lease,token,faces,false));
    CHECK(new_byte_array(context,3,source) == FVM_OK);
    FVM_ObjectRootScope source_root(context,source.object);
    ByteArray *bytes = byte_array(context,source);
    CHECK(bytes);
    bytes->position = 1;
    bytes->little = true;
    const Bytes valid = atf(true,cube), wrong = atf(false,cube);
    bytes->data.assign(valid.begin(),valid.end());
    args[0] = texture;
    args[1] = source;
    fvm_value_boolean(&args[2],false);
    CHECK(call(old,Upload,3,args,out) == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK);
    bytes->data.assign(wrong.begin(),wrong.end());
    CHECK(call(modern,Upload,3,args,out) == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK &&
        pixels(*lease,token,faces,false));
    bytes->data.assign(valid.begin(),valid.end());
    bytes->data[8] = 255; // Later-version marker, rejected before decoding. / Маркер новой версии.
    CHECK(call(modern,Upload,3,args,out) == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK &&
        pixels(*lease,token,faces,false));
    bytes->data.assign(valid.begin(),valid.end());
    CHECK(call(modern,Upload,3,args,out) == FVM_OK && pixels(*lease,token,faces,true));
    bytes->data.assign(wrong.begin(),wrong.end());
    CHECK(call(modern,Upload,3,args,out) == FVM_EXCEPTION && fvm_exception_clear(context) == FVM_OK &&
        pixels(*lease,token,faces,true));
    bytes->data.assign(valid.begin(),valid.end());
    CHECK(bytes->position == 1 && bytes->little);
    // An admitted read-only local input can still be shared after previous uploads.
    CHECK(avm2_test::share_native_fixture(*bytes,byte_array_limit(context)));
    CHECK(call(modern,Upload,3,args,out) == FVM_OK && pixels(*lease,token,faces,true));
    // New zero-filled texture for actual async publication. / Новая текстура для async.
    args[0] = fvm_movieclip_storage::object(owner);
    fvm_value_string(&args[1],"compressedAlpha");
    CHECK(call(modern,cube ? Cube : Create,3,args,texture) == FVM_OK);
    FVM_ObjectRootScope async_root(context,texture.object);
    CHECK(stage3d_texture_handle(context,lease,texture,token) == FVM_OK);
    Notice notice = {lease,token,faces,0};
    CHECK(fvm_avm1_set_trace_rooted(context,observed,&notice,0) == FVM_OK);
    CHECK(listen(modern,texture.object));
    args[0] = texture;
    args[1] = source;
    fvm_value_boolean(&args[2],true);
    CHECK(call(modern,Upload,3,args,out) == FVM_OK && stage3d_atf_pending(*lease,token) &&
        pixels(*lease,token,faces,false) && notice.ready == 0);
    {
        ByteArrayWriteAccess access(*bytes);
        access.data()[2]=0; // Corrupt the captured ATF after enqueue.
    }
    CHECK(fvm_gc_collect(context,0) == FVM_OK && drain(context,notice));
    CHECK(bytes->position == 1 && bytes->little && pixels(*lease,token,faces,true));
    CHECK(fvm_avm1_set_trace_rooted(context,0,0,0) == FVM_OK);
    return true;
}


/* [GC:] EN: Load every SWF13..17 domain and test the same device from all.
 * RU: Загрузить домены SWF13..17 и испытать одно устройство из всех. */
bool run(FVM_Context *context, unsigned char first, FVM_AVM2ApiProfile selection)
{
    Bytes root_image = film(first);
    FVM_Object *root = 0, *clips[5] = {};
    CHECK(fvm_context_set_avm2_api_profile(context,selection) == FVM_OK);
    CHECK(fvm_load_memory(context,&root_image[0],root_image.size()) == FVM_OK);
    CHECK(fvm_standard_install(context) == FVM_OK && fvm_swf_root(context,&root) == FVM_OK);
    CHECK(fvm_movieclip_advance(context,root,1) == FVM_OK);
    clips[first-13] = root;
    for (unsigned char version = 13; version <= 17; ++version)
    {
        if (version != first)
        {
            Bytes image = film(version);
            CHECK(fvm_movieclip_load_swf(context,&image[0],image.size(),"other",&clips[version-13]) == FVM_OK);
            CHECK(fvm_gc_pin(context,clips[version-13]) == FVM_OK &&
                fvm_movieclip_advance(context,clips[version-13],1) == FVM_OK);
        }
    }
    CHECK(fvm_stage3d_configure(context,1,0) == FVM_OK);
    FVM_Object *stage = 0;
    FVM_Value planes;
    CHECK(main_stage(context,true,stage) == FVM_OK && read_stage3ds(*stage,0,planes) == FVM_OK);
    FVM_Object *plane = load_object(stage,Stage3DPlaneSlot);
    CHECK(plane && stage3d_request(*plane) == FVM_OK && fvm_stage_prepare_render(context) == FVM_OK);
    FVM_Object *owner = load_object(plane,PlaneContext);
    CHECK(owner);
    FVM_ObjectRootScope owner_root(context,owner);
    const bool modern = selection == FVM_AVM2_API_AUTO || selection == FVM_AVM2_API_FP11_4;
    for (unsigned int i = 0; i < 5; ++i)
    {
        CHECK(profile(clips[i],modern && i == 4));
        FVM_Value args[3], out;
        args[0] = fvm_movieclip_storage::object(owner);
        fvm_value_string(&args[1],"compressedAlpha");
        fvm_value_boolean(&args[2],false);
        if (!modern || i != 4)
        {
            CHECK(call(clips[i],Create,3,args,out) == FVM_EXCEPTION &&
                fvm_exception_clear(context) == FVM_OK);
        }
    }
    if (modern)
    {
        CHECK(transfer(clips[4],clips[0],owner,false));
        CHECK(transfer(clips[4],clips[3],owner,true));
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


/* EN: Isolate profiles and root loading orders in both engines.
 * RU: Изолировать профили и порядки загрузки корня в обоих движках. */
bool engine(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    const FVM_AVM2ApiProfile selections[] = {FVM_AVM2_API_AUTO,FVM_AVM2_API_FP11_3,FVM_AVM2_API_FP11_4};
    for (size_t i = 0; i < sizeof(selections)/sizeof(selections[0]); ++i)
    {
        for (unsigned char first = 13; first <= 17; first += 4)
        {
            FVM_Context *context = 0;
            FVM_ExecutionStats stats;
            stats.struct_size = sizeof(stats);
            const bool ok = fvm_context_create(runtime,&context) == FVM_OK &&
                fvm_execution_set_mode(context,mode,0) == FVM_OK &&
                fvm_gc_string_mode(context,FVM_GC_STRINGS_TRACED) == FVM_OK &&
                run(context,first,selections[i]) && fvm_execution_get_stats(context,&stats) == FVM_OK &&
                (mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
                    stats.interpreter_entries && !stats.native_entries);
            fvm_context_destroy(context);
            if (!ok)
            {
                std::fprintf(stderr,"engine=%d root=%u profile=%d\n",mode,unsigned(first),selections[i]);
                return false;
            }
        }
    }
    return true;
}
}


/* EN: Exercise both engines with real mixed-domain ABC, no external SDK.
 * RU: Проверить оба движка настоящим ABC смешанных доменов без внешнего SDK. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    const bool created = fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config,&runtime) == FVM_OK;
    const bool ok = created && engine(runtime,FVM_EXECUTION_INTERPRETER) &&
        (!fvm_jit_available() || engine(runtime,FVM_EXECUTION_JIT));
    fvm_runtime_destroy(runtime);
    std::printf("AVM2 COMPRESSED_ALPHA mixed domains, reflection, 2D/cube sync/async: %s (JIT %d)\n",
        ok ? "PASS" : "FAIL", fvm_jit_available() ? 1 : 0);
    return ok ? 0 : 1;
}
