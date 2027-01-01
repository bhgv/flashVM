/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise local bitmap acquisition, rectangular writeback, alias
 * rejection, budget, cancellation and lock visibility through guest callbacks.
 * RU: Проверить захват изображения, прямоугольную запись, синонимы, бюджет,
 * отмену и видимость блокировки через гостевые вызовы.
 */
#include "native_module/guest.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/standard/bitmap_state.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/capi/fre_values_private.hpp"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/jit.h"
#include "flashvm/property.h"
#include "flashvm/stage.h"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"FRE bitmap:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
using fvm_movieclip_storage::object;
const uint32_t Original = 0x80402010U; /* Original straight ARGB / Исходный ARGB. */
const uint32_t Edited = 0x12345678U; /* New straight ARGB / Новый ARGB. */
const unsigned Width = 3; /* Pixels per row / Пикселей в строке. */
const unsigned Height = 2; /* Rows / Строки. */


enum Scenario
{
    Edit,       /* Mark two pixels / Отметить два пикселя. */
    Operations, /* Return a modified copy / Вернуть изменённую копию. */
    Scalar,     /* Native pixel operations / Операции пикселей. */
    Shadow,     /* Local descriptor collision / Затенённый метод. */
    ReadOnly,   /* Do not invalidate / Без отметки. */
    Abandon,    /* Return before release / Возврат без release. */
    Exception,  /* Throw before release / Исключение до release. */
    Budget,     /* Exact allocation / Точное выделение. */
    TooLarge,   /* One byte too few / Не хватает байта. */
    Disposed    /* Disposed resource / Уничтоженный ресурс. */
};


struct Probe
{
    Scenario action; /* Current scenario / Текущий сценарий. */
    bool alpha;      /* Source transparency / Прозрачность источника. */
    bool valid;      /* Callback checks / Проверки обработчика. */
    FREObject stale; /* Earlier invocation / Предыдущий вызов. */
};


Probe probe = {Edit, true, false, 0}; /* Owner test state / Состояние теста. */


/* EN: Pack stored RGBA into one straight ARGB word for independent comparison.
 * RU: Собрать хранимый RGBA в слово ARGB для независимой проверки. */
uint32_t pixel(const FVM_BitmapState &state, size_t i)
{
    const unsigned char *p = state.pixels.begin()+i*4U;
    return (static_cast<uint32_t>(p[3])<<24) | (static_cast<uint32_t>(p[0])<<16) |
        (static_cast<uint32_t>(p[1])<<8) | p[2];
}


/* EN: Make a two-row native bitmap containing one known RGBA value.
 * RU: Создать нативный растр из двух строк с известным значением RGBA. */
FVM_Result image(FVM_Context *owner, bool alpha, FVM_Value &value)
{
    fvm_detail::vector<unsigned char> data(Width*Height*4U);
    for (size_t i = 0; i < data.size(); i += 4)
    {
        data[i] = 0x40;
        data[i+1] = 0x20;
        data[i+2] = 0x10;
        data[i+3] = alpha ? 0x80 : 0xff;
    }
    return fvm_bitmap_create_pixels(owner, Width, Height, alpha, data, &value);
}


/* EN: Borrow one NUL-terminated test name as an FRE method or field key.
 * RU: Заимствовать имя с нулём для обращения к методу или полю FRE. */
const uint8_t *key(const char *text)
{
    return reinterpret_cast<const uint8_t *>(text);
}


/* EN: Read a scalar and exercise the four pixel methods across aliases of
 * one live image. Restore the original pixel before testing bulk operations.
 * RU: Прочитать поля и вызвать четыре метода пикселей через два токена
 * одного изображения. Восстановить пиксель до проверки массовых операций. */
bool pixel_methods(FREObject token, FREObject alias)
{
    FREObject result = 0, exception = token;
    uint32_t word = 0;
    CHECK(FREGetObjectProperty(token,key("width"),&result,&exception) == FRE_OK);
    CHECK(FREGetObjectAsUint32(result,&word) == FRE_OK && word == Width);
    CHECK(FRESetObjectProperty(token,key("width"),result,&exception) == FRE_READ_ONLY);
    CHECK(FREGetObjectProperty(token,key("height"),&result,&exception) == FRE_OK);
    CHECK(FREGetObjectAsUint32(result,&word) == FRE_OK && word == Height);
    CHECK(FREGetObjectProperty(token,key("transparent"),&result,&exception) == FRE_OK);
    CHECK(FREGetObjectAsBool(result,&word) == FRE_OK && word == (probe.alpha ? 1U : 0U));
    CHECK(FREGetObjectProperty(token,key("rectangle"),&result,&exception) == FRE_NO_SUCH_NAME);
    FREObject args[3] = {0,0,0};
    CHECK(FRENewObjectFromInt32(1,args) == FRE_OK);
    CHECK(FRENewObjectFromInt32(0,args+1) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0xfe123456U,args+2) == FRE_OK);
    CHECK(FRECallObjectMethod(token,key("setPixel"),3,args,&result,&exception) == FRE_OK && !result);
    CHECK(FRECallObjectMethod(alias,key("getPixel32"),2,args,&result,&exception) == FRE_OK);
    CHECK(FREGetObjectAsUint32(result,&word) == FRE_OK && word == (probe.alpha ? 0x80123456U : 0xff123456U));
    CHECK(FRECallObjectMethod(token,key("setPixel32"),3,args,0,&exception) == FRE_OK);
    CHECK(FRECallObjectMethod(alias,key("getPixel"),2,args,&result,0) == FRE_OK);
    CHECK(FREGetObjectAsUint32(result,&word) == FRE_OK && word == 0x123456U);
    CHECK(FRECallObjectMethod(token,key("getPixel32"),2,args,&result,&exception) == FRE_OK);
    CHECK(FREGetObjectAsUint32(result,&word) == FRE_OK && word == (probe.alpha ? 0xfe123456U : 0xff123456U));
    const FREObject before = result;
    CHECK(FRECallObjectMethod(token,key("dispose"),0,0,&result,&exception) == FRE_NO_SUCH_NAME);
    CHECK(FRECallObjectMethod(token,key("getPixel"),3,args,&result,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromDouble(1.25,args) == FRE_OK);
    CHECK(FRECallObjectMethod(token,key("setPixel32"),3,args,&result,&exception) == FRE_TYPE_MISMATCH);
    CHECK(result == before && exception == token);
    CHECK(FRENewObjectFromInt32(-1,args) == FRE_OK);
    CHECK(FRECallObjectMethod(token,key("getPixel32"),2,args,&result,0) == FRE_OK);
    CHECK(FREGetObjectAsUint32(result,&word) == FRE_OK && !word);
    CHECK(FRECallObjectMethod(token,key("setPixel32"),3,args,0,0) == FRE_OK);
    CHECK(FRENewObjectFromInt32(1,args) == FRE_OK);
    CHECK(FRENewObjectFromInt32(-1,args+2) == FRE_OK);
    CHECK(FRECallObjectMethod(token,key("setPixel32"),3,args,0,0) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObjectFromUint32(Original,args+2) == FRE_OK);
    CHECK(FRECallObjectMethod(alias,key("setPixel32"),3,args,&result,&exception) == FRE_OK);
    return !result && exception == token;
}


/* EN: Check both descriptor versions, exact dirty union, alias and stale tokens.
 * RU: Проверить две версии записи, точное объединение областей и токены. */
bool exercise(uint32_t argc, FREObject argv[])
{
    CHECK(argc >= 1);
    FREObject token = argv[0];
    FREObjectType type = FRE_TYPE_NULL;
    CHECK(FREGetObjectType(token, &type) == FRE_OK && type == FRE_TYPE_BITMAPDATA);
    if (probe.stale)
    {
        CHECK(FREGetObjectType(probe.stale, &type) == FRE_INVALID_OBJECT);
    }
    probe.stale = token;
    FREBitmapData2 view = {99, 0, 0, 0, 0, 0, 0};
    FREByteArray bytes = {99, 0};
    CHECK(FREAcquireByteArray(token, &bytes) == FRE_TYPE_MISMATCH && bytes.length == 99);
    CHECK(FREAcquireBitmapData2(token, 0) == FRE_INVALID_ARGUMENT);
    CHECK(FREReleaseBitmapData(token) == FRE_ILLEGAL_STATE);
    if (probe.action == Scalar)
    {
        return pixel_methods(token,argc > 1 ? argv[1] : token);
    }
    if (probe.action == Shadow)
    {
        FREObject result = token;
        CHECK(FRECallObjectMethod(token,key("pixelDissolve"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("perlinNoise"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("noise"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("paletteMap"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("hitTest"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("draw"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("compare"),1,&token,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("clone"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("scroll"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FRECallObjectMethod(token,key("getPixel32"),0,0,&result,0) == FRE_NO_SUCH_NAME);
        CHECK(FREGetObjectProperty(token,key("width"),&result,0) == FRE_NO_SUCH_NAME);
        return result == token;
    }
    if (probe.action == TooLarge || probe.action == Disposed)
    {
        if (probe.action == Disposed)
        {
            FREObject result = token;
            CHECK(FREGetObjectProperty(token,key("width"),&result,0) == FRE_ILLEGAL_STATE);
            CHECK(FRECallObjectMethod(token,key("getPixel32"),0,0,&result,0) == FRE_ILLEGAL_STATE);
            CHECK(result == token);
        }
        CHECK(FREAcquireBitmapData2(token, &view) ==
            (probe.action == TooLarge ? FRE_INSUFFICIENT_MEMORY : FRE_ILLEGAL_STATE));
        return view.width == 99 && !view.bits32;
    }
    if (probe.action == ReadOnly)
    {
        FREBitmapData legacy = {};
        CHECK(FREAcquireBitmapData(token, &legacy) == FRE_OK);
        CHECK(legacy.width == Width && legacy.height == Height && legacy.lineStride32 == Width &&
            legacy.hasAlpha == (probe.alpha ? 1U : 0U) && !legacy.isPremultiplied);
        legacy.bits32[1] = 0;
        return FREReleaseBitmapData(token) == FRE_OK;
    }
    CHECK(FREAcquireBitmapData2(token, &view) == FRE_OK);
    CHECK(view.width == Width && view.height == Height && view.lineStride32 == Width &&
        view.hasAlpha == (probe.alpha ? 1U : 0U) && !view.isPremultiplied && !view.isInvertedY);
    CHECK(FREGetObjectType(token, &type) == FRE_ILLEGAL_STATE);
    CHECK(FREGetObjectProperty(token,key("width"),0,0) == FRE_ILLEGAL_STATE);
    CHECK(FRECallObjectMethod(token,key("getPixel"),0,0,0,0) == FRE_ILLEGAL_STATE);
    CHECK(FREAcquireByteArray(token, &bytes) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseByteArray(token) == FRE_TYPE_MISMATCH);
    CHECK(FREInvalidateBitmapDataRect(token, 2, 1, 0xffffffffU, 1) == FRE_INVALID_ARGUMENT);
    if (argc > 1)
    {
        CHECK(argv[1] != token && FREReleaseBitmapData(argv[1]) == FRE_ILLEGAL_STATE);
        CHECK(FREInvalidateBitmapDataRect(argv[1], 0, 0, Width, Height) == FRE_ILLEGAL_STATE);
    }
    for (size_t i = 0; i < Width*Height; ++i)
    {
        view.bits32[i] = Edited;
    }
    CHECK(FREInvalidateBitmapDataRect(token, 0, 0, 1, 1) == FRE_OK);
    CHECK(FREInvalidateBitmapDataRect(token, 2, 1, 1, 1) == FRE_OK);
    CHECK(FREInvalidateBitmapDataRect(token, Width, Height, 0, 0) == FRE_OK);
    if (probe.action == Abandon || probe.action == Exception)
    {
        return true;
    }
    // EN: Descriptor fields cannot redirect the commit. / RU: Поля не перенаправляют запись.
    view.width = 0;
    view.bits32 = 0;
    CHECK(FREReleaseBitmapData(token) == FRE_OK);
    CHECK(FREReleaseBitmapData(token) == FRE_ILLEGAL_STATE);
    return true;
}


#include "fre_bitmap_operations.inc"
#include "fre_bitmap_color.inc"
#include "fre_bitmap_draw.inc"
#include "fre_bitmap_dissolve.inc"
#include "fre_bitmap_perlin.inc"
#include "fre_bitmap_noise.inc"
#include "fre_bitmap_palette.inc"
#include "fre_bitmap_transfer.inc"
#include "fre_bitmap_argb.inc"
#include "fre_bitmap_bounds.inc"
#include "fre_bitmap_compare.inc"
#include "fre_bitmap_threshold.inc"
#include "fre_bitmap_hit.inc"


/* EN: Return the current bitmap token or simulate an extension exception.
 * RU: Вернуть токен bitmap или имитировать исключение расширения. */
FREObject edit(FREContext, void *, uint32_t argc, FREObject argv[])
{
    if (probe.action == Operations)
    {
        FREObject copy = 0;
        probe.valid = argc && draw_images(argv[0]) && color_images(argv[0]) && masked_bounds(argv[0]) && pixel_buffers(argv[0]) && channels(argv[0]) &&
            hit_tests(argv[0]) && comparisons(argv[0]) && thresholds(argv[0]) &&
            noises(argv[0]) && perlin_images(argv[0]) && dissolves(argv[0]) &&
            palettes(argv[0]) && transfers(argv[0]) && operations(argv[0],copy);
        return copy;
    }
    probe.valid = exercise(argc, argv);
    if (probe.action == Exception)
    {
        throw 1;
    }
    return probe.valid ? argv[0] : 0;
}


/* EN: Register the tested callback. RU: Зарегистрировать обработчик теста. */
void publish(void *, const uint8_t *, FREContext, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {reinterpret_cast<const uint8_t *>("edit"), 0, edit};
    *count = 1;
    *table = &entry;
}


/* EN: Provide the callback table initializer. RU: Выдать инициализатор таблицы. */
void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = 0;
    *init = publish;
    *finish = 0;
}


/* EN: Verify that only two marked pixels have changed; the middle remains original.
 * RU: Проверить изменение лишь двух отмеченных пикселей, середина исходная. */
bool pixels(const FVM_BitmapState &state, bool alpha, bool written)
{
    const uint32_t a = alpha ? Original : (Original | 0xff000000U);
    const uint32_t b = alpha ? Edited : (Edited | 0xff000000U);
    for (size_t i = 0; i < Width*Height; ++i)
    {
        CHECK(pixel(state,i) == (written && (i == 0 || i == Width*Height-1U) ? b : a));
    }
    return true;
}


/* [GC:] EN: Exercise a guest-owned local bitmap and a real issued FRE Function.
 * RU: Проверить локальный растр гостя и реально выданную функцию FRE. */
bool run(FVM_Context *owner, FVM_ExecutionMode mode)
{
    const avm2_test::Bytes movie = film(51);
    FVM_Object *root = 0, *fn = 0;
    FVM_FREExtension *extension = 0;
    FVM_FREContext *instance = 0;
    CHECK(fvm_execution_set_mode(owner, mode, 0) == FVM_OK);
    CHECK(fvm_air_load_memory(owner, FVM_AIR_51, &movie[0], movie.size()) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK && fvm_swf_root(owner, &root) == FVM_OK);
    CHECK(fvm_movieclip_advance(owner, root, 1) == FVM_OK);
    CHECK(fvm_fre_extension_open(owner, initialize, 0, &extension) == FVM_OK);
    CHECK(fvm_fre_context_create(extension, 0, &instance) == FVM_OK);
    CHECK(fvm_fre_context_function(instance, "edit", 4, &fn) == FVM_OK);
    CHECK(scratch_budget(owner));
    CHECK(color_budget(owner));
    CHECK(draw_budget(owner));
    CHECK(perlin_budget(owner));
    CHECK(noise_budget(owner));
    CHECK(transfer_budget(owner));
    CHECK(pixel_budget(owner,root));
    CHECK(bounds_budget(owner,root));
    CHECK(compare_budget(owner));
    FVM_Value args[4], out;
    args[0] = object(fn);
    fvm_value_undefined(args+1);
    for (unsigned opaque = 0; opaque < 2; ++opaque)
    {
        probe.alpha = !opaque;
        CHECK(image(owner, probe.alpha,args[2]) == FVM_OK);
        FVM_ObjectRootScope retained(owner,args[2].object);
        args[3] = args[2];
        FVM_BitmapState *bitmap = fvm_bitmap_pixels(args[2].object);
        CHECK(bitmap && pixels(*bitmap,probe.alpha,false));
        CHECK(clone_budget(owner,args[2],*bitmap));
        probe.action = Operations;
        CHECK(guest(root, Direct,args,out) == FVM_OK && probe.valid && out.type == FVM_VALUE_OBJECT);
        CHECK(out.object != args[2].object && pixels(*bitmap,probe.alpha,false));
        FVM_BitmapState *copy = fvm_bitmap_pixels(out.object);
        CHECK(copy && pixel(*copy,1) == (probe.alpha ? Edited : Edited | 0xff000000U));
        probe.action = ReadOnly;
        CHECK(guest(root, Direct,args,out) == FVM_OK && probe.valid && out.object == args[2].object);
        CHECK(pixels(*bitmap,probe.alpha,false));
        for (unsigned a = Abandon; a <= Exception; ++a)
        {
            probe.action = static_cast<Scenario>(a);
            CHECK(guest(root, Direct,args,out) != FVM_OK && probe.valid && pixels(*bitmap,probe.alpha,false));
        }
        int requested = 0;
        CHECK(fvm_stage_take_update(owner,&requested) == FVM_OK);
        probe.action = Scalar;
        CHECK(guest(root, Direct,args,out) == FVM_OK && probe.valid);
        CHECK(fvm_stage_get_update(owner,&requested) == FVM_OK && requested);
        CHECK(fvm_bitmap_lock_picture(*args[2].object,true) == FVM_OK);
        CHECK(fvm_stage_take_update(owner,&requested) == FVM_OK);
        probe.action = Scalar;
        CHECK(fvm_fre_invoke(owner,&probe,edit,0,2,args+2,&out) == FVM_OK && probe.valid);
        CHECK(guest(root, Direct,args,out) == FVM_OK && probe.valid && pixels(*bitmap,probe.alpha,false));
        CHECK(fvm_stage_get_update(owner,&requested) == FVM_OK && !requested);
        probe.action = Edit;
        CHECK(guest(root, Direct,args,out) == FVM_OK && probe.valid && out.object == args[2].object);
        CHECK(pixels(*bitmap,probe.alpha,true));
        CHECK(pixels(*fvm_bitmap_paint_source(args[2].object),probe.alpha,false));
        CHECK(fvm_stage_get_update(owner,&requested) == FVM_OK && !requested);
        CHECK(fvm_bitmap_lock_picture(*args[2].object,false) == FVM_OK);
        CHECK(fvm_stage_get_update(owner,&requested) == FVM_OK && requested);
        CHECK(pixels(*fvm_bitmap_paint_source(args[2].object),probe.alpha,true));
        args[2].object->properties["clone"] = args[1];
        args[2].object->properties["pixelDissolve"] = args[1];
        args[2].object->properties["perlinNoise"] = args[1];
        args[2].object->properties["noise"] = args[1];
        args[2].object->properties["paletteMap"] = args[1];
        args[2].object->properties["hitTest"] = args[1];
        args[2].object->properties["draw"] = args[1];
        args[2].object->properties["compare"] = args[1];
        args[2].object->properties["scroll"] = args[1];
        args[2].object->properties["getPixel32"] = args[1];
        args[2].object->properties["width"] = args[1];
        probe.action = Shadow;
        CHECK(guest(root, Direct,args,out) == FVM_OK && probe.valid);
        bitmap->disposed = true;
        probe.action = Disposed;
        CHECK(guest(root, Direct,args,out) == FVM_OK && probe.valid);
    }
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(owner,&stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    CHECK(fvm_fre_context_dispose(instance) == FVM_OK);
    CHECK(fvm_fre_extension_close(extension) == FVM_OK);
    return true;
}


/* [GC:] EN: Direct boundary call, explicitly pin the operand for this private path.
 * RU: Прямой вызов границы, явный корень для аргумента частного пути. */
bool limit(FVM_Context *owner, bool enough)
{
    FVM_Value input, out;
    CHECK(image(owner,true,input) == FVM_OK);
    FVM_ObjectRootScope pinned(owner,input.object);
    probe.alpha = true;
    probe.action = enough ? Budget : TooLarge;
    CHECK(fvm_fre_invoke(owner,&probe,edit,0,1,&input,&out) == FVM_OK && probe.valid);
    CHECK(out.object == input.object);
    return pixels(*fvm_bitmap_pixels(input.object),true,enough);
}
}


/* EN: Independently exercise exact budgets and the two execution modes.
 * RU: Независимо проверить точные бюджеты и два движка. */
int main()
{
    FREBitmapData2 view = {};
    if (FREAcquireBitmapData2(0,&view) != FRE_WRONG_THREAD)
    {
        return 1;
    }
    for (unsigned i = 0; i < 4; ++i)
    {
        if (i == 3 && !fvm_jit_available())
        {
            continue;
        }
        FVM_Config config;
        FVM_Runtime *runtime = 0;
        FVM_Context *owner = 0;
        if (fvm_config_init(&config) != FVM_OK)
        {
            return 1;
        }
        if (i < 2)
        {
            config.memory_limit_bytes = sizeof(FREObject)+sizeof(FVM_Value)+Width*Height*4U+1U-i;
        }
        if (fvm_runtime_create(&config,&runtime) != FVM_OK || fvm_context_create(runtime,&owner) != FVM_OK)
        {
            return 1;
        }
        const bool ok = i < 2 ? limit(owner,!i) : run(owner,i == 2 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT);
        fvm_context_destroy(owner);
        fvm_runtime_destroy(runtime);
        std::printf("FRE BitmapData %s %s\n",i < 2 ? (i ? "budget reject" : "budget exact") :
            (i == 2 ? "interpreter" : "JIT"),ok ? "PASS" : "FAIL");
        if (!ok)
        {
            return 1;
        }
    }
    return 0;
}
