/* Copyright (c) 2026 bhgv
 * [GC:] EN: Test trusted FRE constructors, callback roots, sparse arrays and
 * exact budget boundaries through private dispatch and AIR SWF51 guest calls.
 * RU: Проверить встроенные конструкторы FRE, корни вызова, разреженные массивы
 * и границы бюджета через закрытый вызов и AIR SWF51.
 */
#include "native_module/guest.hpp"
#include "../src/capi/fre_frame.hpp"
#include "flashvm/property.h"
#include "../src/capi/fre_values_private.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/avm2/loader.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/standard/bitmap_state.hpp"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/fre.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/standard.h"
#include <cstdio>
#include <cstring>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"FRE construct:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

struct Probe
{
    FVM_Context *owner; /* Borrowed context / Контекст. */
    FREObject stale;    /* Previous invalid token / Старый неверный токен. */
    bool valid;         /* Callback assertions / Проверки вызова. */
    bool lifecycle;     /* Constructor refused during initialization / Отказ при инициализации. */
    bool short_budget;  /* One byte below boundary / На байт меньше границы. */
};
Probe probe = {0,0,false,false,false};
const uint8_t sample[] = {'a',0,'b',0}; /* Counted string / Строка с длиной. */


/* EN: Borrow class name as bytes. RU: Заимствовать имя как байты. */
const uint8_t *name(const char *text)
{
    return reinterpret_cast<const uint8_t *>(text);
}


/* EN: Require an exact token type. RU: Требовать точный тип токена. */
bool typed(FREObject token, FREObjectType expected)
{
    FREObjectType type = FRE_TYPE_NULL;
    return FREGetObjectType(token,&type) == FRE_OK && type == expected;
}


/* EN: Read a numeric native property without exposing a VM pointer.
 * RU: Прочитать числовое встроенное свойство без адреса памяти VM. */
bool byte_number(FREObject byte, const char *key, uint32_t expected)
{
    FREObject value = 0;
    uint32_t number = 0;
    return FREGetObjectProperty(byte,name(key),&value,0) == FRE_OK &&
        FREGetObjectAsUint32(value,&number) == FRE_OK && number == expected;
}


/* [GC:] EN: Allocate, grow, write and shrink a local ByteArray with strict
 * typed arguments, preserving its retained token across a collection.
 * RU: Создать, увеличить, записать и уменьшить локальный ByteArray,
 * сохранить удерживаемый токен при сборке мусора. */
bool exercise_bytes(bool guest, FREObject &byte)
{
    FREObject sentinel = reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1));
    FREObject result = sentinel, exception = sentinel, number = 0;
    CHECK(FRENewObject(name("flash.utils.ByteArray"),1,&sentinel,&result,&exception) == FRE_INVALID_ARGUMENT);
    CHECK(result == sentinel && exception == sentinel);
    CHECK(FRENewObject(name("flash.utils::ByteArray"),0,0,&byte,&exception) == FRE_OK &&
        typed(byte,FRE_TYPE_BYTEARRAY) && exception == sentinel);
    CHECK(byte_number(byte,"length",0) && byte_number(byte,"position",0) &&
        byte_number(byte,"objectEncoding",guest ? 0 : 3));
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(byte,&view) == FRE_OK && !view.length && !view.bytes);
    CHECK(FREGetObjectProperty(byte,name("length"),&result,&exception) == FRE_ILLEGAL_STATE);
    CHECK(FRESetObjectProperty(byte,name("length"),0,&exception) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseByteArray(byte) == FRE_OK && result == sentinel && exception == sentinel);
    CHECK(FRENewObjectFromUint32(5,&number) == FRE_OK);
    CHECK(FRESetObjectProperty(byte,name("bytesAvailable"),number,0) == FRE_READ_ONLY);
    CHECK(FREGetObjectProperty(byte,name("shareable"),&result,0) == FRE_NO_SUCH_NAME && result == sentinel);
    CHECK(FRESetObjectProperty(byte,name("length"),number,0) == FRE_OK && byte_number(byte,"length",5));
    CHECK(FRESetObjectProperty(byte,name("position"),number,0) == FRE_OK && byte_number(byte,"bytesAvailable",0));
    CHECK(FREAcquireByteArray(byte,&view) == FRE_OK && view.length == 5);
    for (unsigned int i = 0; i < view.length; ++i)
    {
        CHECK(!view.bytes[i]);
        view.bytes[i] = static_cast<uint8_t>(i+1);
    }
    CHECK(FREReleaseByteArray(byte) == FRE_OK);
    CHECK(FRENewObjectFromDouble(2.5,&number) == FRE_OK);
    CHECK(FRESetObjectProperty(byte,name("length"),number,0) == FRE_TYPE_MISMATCH);
    CHECK(FRENewObjectFromUint32(0xffffffffU,&number) == FRE_OK);
    CHECK(FRESetObjectProperty(byte,name("length"),number,0) == FRE_INSUFFICIENT_MEMORY &&
        byte_number(byte,"length",5));
    CHECK(FRENewObjectFromUint32(3,&number) == FRE_OK);
    CHECK(FRESetObjectProperty(byte,name("length"),number,0) == FRE_OK &&
        byte_number(byte,"position",3) && byte_number(byte,"length",3));
    CHECK(FRESetObjectProperty(byte,name("objectEncoding"),number,0) == FRE_OK);
    const uint8_t little[] = "littleEndian";
    CHECK(FRENewObjectFromUTF8(sizeof(little),little,&result) == FRE_OK);
    CHECK(FRESetObjectProperty(byte,name("endian"),result,0) == FRE_OK);
    if (!guest)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    CHECK(FREAcquireByteArray(byte,&view) == FRE_OK && view.length == 3 &&
        view.bytes[0] == 1 && view.bytes[1] == 2 && view.bytes[2] == 3);
    CHECK(FREReleaseByteArray(byte) == FRE_OK);
    return true;
}


/* [GC:] EN: Construct, acquire and edit independently owned native pixels;
 * reject malformed input, active views and an altered prototype descriptor.
 * RU: Создать, захватить и изменить независимые пиксели; отклонить неверные
 * аргументы, действующий захват и изменённый дескриптор прототипа. */
bool exercise_bitmap(bool guest, FREObject &bitmap)
{
    FREObject sentinel = reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1));
    FREObject result = sentinel, exception = sentinel, zero = 0;
    FREObject args[4] = {0,0,0,0};
    CHECK(FRENewObjectFromUint32(2,&args[0]) == FRE_OK);
    CHECK(FRENewObjectFromUint32(3,&args[1]) == FRE_OK);
    CHECK(FRENewObjectFromBool(1,&args[2]) == FRE_OK);
    CHECK(FRENewObjectFromUint32(0x12345678U,&args[3]) == FRE_OK);
    CHECK(FRENewObject(name("BitmapData"),1,args,&result,&exception) == FRE_INVALID_ARGUMENT);
    FREObject stale[] = {sentinel,args[1]};
    CHECK(FRENewObject(name("BitmapData"),2,stale,&result,&exception) == FRE_INVALID_OBJECT);
    CHECK(FRENewObjectFromUint32(0,&zero) == FRE_OK);
    FREObject invalid[] = {zero,args[1]};
    CHECK(FRENewObject(name("BitmapData"),2,invalid,&result,&exception) == FRE_INVALID_ARGUMENT);
    invalid[0] = args[2];
    CHECK(FRENewObject(name("BitmapData"),2,invalid,&result,&exception) == FRE_TYPE_MISMATCH);
    CHECK(result == sentinel && exception == sentinel);
    fvm_detail::map<fvm_detail::string,FVM_NativeEntry>::iterator registered =
        probe.owner->constructors.find("flash.display.BitmapData");
    CHECK(registered != probe.owner->constructors.end());
    FVM_Object *klass = registered->second.root;
    CHECK(klass);
    // A watcher descriptor must not get invoked, nor be bypassed as a guest constructor.
    klass->watchers["prototype"] = klass;
    CHECK(FRENewObject(name("BitmapData"),4,args,&result,&exception) == FRE_ILLEGAL_STATE);
    klass->watchers.erase("prototype");
    CHECK(result == sentinel && exception == sentinel);
    CHECK(FRENewObject(name("flash.display::BitmapData"),4,args,&bitmap,&exception) == FRE_OK &&
        typed(bitmap,FRE_TYPE_BITMAPDATA) && exception == sentinel);
    FREBitmapData2 view;
    CHECK(FREAcquireBitmapData2(bitmap,&view) == FRE_OK && view.width == 2 && view.height == 3 &&
        view.hasAlpha && !view.isPremultiplied && !view.isInvertedY && view.lineStride32 == 2);
    for (unsigned i = 0; i < 6; ++i)
    {
        CHECK(view.bits32[i] == 0x12345678U);
    }
    CHECK(FRENewObject(name("BitmapData"),2,args,&result,&exception) == FRE_ILLEGAL_STATE);
    view.bits32[0] = 0xaaff1100U;
    view.bits32[1] = 0;
    CHECK(FREInvalidateBitmapDataRect(bitmap,0,0,1,1) == FRE_OK);
    CHECK(FREReleaseBitmapData(bitmap) == FRE_OK);
    if (!guest)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    CHECK(FREAcquireBitmapData2(bitmap,&view) == FRE_OK && view.bits32[0] == 0xaaff1100U &&
        view.bits32[1] == 0x12345678U);
    CHECK(FREReleaseBitmapData(bitmap) == FRE_OK);
    CHECK(FRENewObjectFromBool(0,&args[2]) == FRE_OK);
    CHECK(FRENewObject(name("flash.display.BitmapData"),4,args,&result,0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(result,&view) == FRE_OK && !view.hasAlpha && view.bits32[0] == 0xff345678U);
    CHECK(FREReleaseBitmapData(result) == FRE_OK);
    CHECK(FRENewObject(name("BitmapData"),2,args,&result,0) == FRE_OK);
    CHECK(FREAcquireBitmapData2(result,&view) == FRE_OK && view.hasAlpha && view.bits32[5] == 0xffffffffU);
    CHECK(FREReleaseBitmapData(result) == FRE_OK);
    return true;
}


#include "fre_error_construct.inc"
#include "fre_geometry.inc"
#include "fre_geometry_methods.inc"
#include "fre_matrix.inc"


/* [GC:] EN: Check error outputs, sparse length and packed values, restoring
 * the independent root even after an explicit collection in private dispatch.
 * RU: Проверить выходы отказа, разреженную длину и элементы; удержать корень
 * даже при явном сборщике в закрытом вызове. */
bool exercise(uint32_t argc, FREObject argv[], FREObject &out)
{
    FREObject sentinel = reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1));
    FREObject result = sentinel, exception = sentinel;
    CHECK(exercise_errors(sentinel,argc != 0));
    CHECK(FRENewObject(name("Unknown"),0,0,&result,&exception) == FRE_NO_SUCH_NAME);
    CHECK(result == sentinel && exception == sentinel);
    const uint8_t invalid[] = {0xc0,0x80,0};
    CHECK(FRENewObject(invalid,0,0,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Array"),1,0,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Array"),0,0,0,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObject(name("Array"),1,&sentinel,&result,&exception) == FRE_INVALID_OBJECT);
    if (probe.stale)
    {
        CHECK(FRENewObject(name("Array"),1,&probe.stale,&result,0) == FRE_INVALID_OBJECT);
    }
    CHECK(result == sentinel && exception == sentinel);
    if (argc)
    {
        FREByteArray view = {0,0};
        CHECK(argc == 1 && FREAcquireByteArray(argv[0],&view) == FRE_OK);
        CHECK(FRENewObject(name("Array"),0,0,&result,0) == FRE_ILLEGAL_STATE);
        CHECK(FREReleaseByteArray(argv[0]) == FRE_OK);
    }
    FREObject obj = 0, n = 0, text = 0, sparse = 0, cell = 0;
    CHECK(FRENewObject(name("Object"),0,0,&obj,&exception) == FRE_OK && typed(obj,FRE_TYPE_OBJECT));
    CHECK(FRENewObjectFromDouble(-1,&n) == FRE_OK);
    CHECK(FRENewObject(name("Array"),1,&n,&result,0) == FRE_INVALID_ARGUMENT && result == sentinel);
    CHECK(FRENewObjectFromDouble(1.5,&n) == FRE_OK);
    CHECK(FRENewObject(name("Array"),1,&n,&result,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRENewObjectFromUint32(0xffffffffU,&n) == FRE_OK);
    CHECK(FRENewObject(name("Array"),1,&n,&sparse,0) == FRE_OK && typed(sparse,FRE_TYPE_ARRAY));
    uint32_t length = 0;
    CHECK(FREGetArrayLength(sparse,&length) == FRE_OK && length == 0xffffffffU);
    CHECK(FREGetArrayElementAt(sparse,0xffffffffU-1U,&cell) == FRE_OK && cell);
    FREObjectType kind = FRE_TYPE_NULL;
    CHECK(FREGetObjectType(cell,&kind) == FRE_INVALID_OBJECT);
    CHECK(FRESetArrayElementAt(sparse,0xffffffffU-1U,obj) == FRE_OK);
    CHECK(FRENewObjectFromUTF8(sizeof(sample),sample,&text) == FRE_OK);
    FREObject byte = 0;
    CHECK(exercise_bytes(argc != 0, byte));
    FREObject bitmap = 0;
    CHECK(exercise_bitmap(argc != 0,bitmap));
    CHECK(exercise_geometry(argc != 0));
    CHECK(geometry_calls(argc != 0));
    CHECK(matrix_calls(argc != 0));
    CHECK(derived_calls(argc != 0));
    FREObject items[] = {text,0,obj,sparse,byte,bitmap};
    CHECK(FRENewObject(name("Array"),6,items,&out,&exception) == FRE_OK && exception == sentinel);
    if (!argc)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    CHECK(FREGetArrayLength(out,&length) == FRE_OK && length == 6);
    CHECK(FREGetArrayElementAt(out,0,&cell) == FRE_OK);
    const uint8_t *bytes = 0;
    CHECK(FREGetObjectAsUTF8(cell,&length,&bytes) == FRE_OK && length == sizeof(sample) &&
        !std::memcmp(bytes,sample,sizeof(sample)));
    CHECK(FREGetArrayElementAt(out,1,&cell) == FRE_OK && !cell);
    CHECK(FREGetArrayElementAt(out,2,&cell) == FRE_OK && typed(cell,FRE_TYPE_OBJECT));
    CHECK(FREGetArrayElementAt(out,3,&cell) == FRE_OK && typed(cell,FRE_TYPE_ARRAY));
    CHECK(FREGetArrayLength(cell,&length) == FRE_OK && length == 0xffffffffU);
    probe.stale = out;
    return true;
}


/* EN: Trusted callback; results return through the ordinary FRE dispatch.
 * RU: Доверенный обработчик; результат возвращается обычным механизмом FRE. */
FREObject create(FREContext, void *, uint32_t argc, FREObject argv[])
{
    FREObject out = 0;
    probe.valid = exercise(argc,argv,out);
    return probe.valid ? out : 0;
}


/* EN: Check exact one-cell budget and unchanged outputs on refusal.
 * RU: Проверить точную границу одной ячейки и неизменные выходы при отказе. */
FREObject budget(FREContext, void *, uint32_t, FREObject[])
{
    FREObject zero = 0, result = reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1));
    FREObject exception = result, prior = result;
    const FREResult status = FRENewObject(name("Array"),1,&zero,&result,&exception);
    probe.valid = exception == prior && (probe.short_budget ?
        status == FRE_INSUFFICIENT_MEMORY && result == prior : status == FRE_OK && result);
    return probe.valid && !probe.short_budget ? result : 0;
}


/* EN: Exact logical BitmapData budget, including the numeric token, rooted
 * result and its four-byte pixel. RU: Точный логический бюджет BitmapData:
 * числовой токен, корень результата и четыре байта пикселя. */
FREObject bitmap_budget(FREContext, void *, uint32_t, FREObject[])
{
    FREObject result = reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1));
    FREObject prior = result, exception = result, side = 0;
    if (FRENewObjectFromUint32(1,&side) != FRE_OK)
    {
        probe.valid = false;
        return 0;
    }
    FREObject args[] = {side,side};
    const FREResult status = FRENewObject(name("BitmapData"),2,args,&result,&exception);
    probe.valid = exception == prior && (probe.short_budget ?
        status == FRE_INSUFFICIENT_MEMORY && result == prior : status == FRE_OK && result);
    return probe.valid && !probe.short_budget ? result : 0;
}


/* EN: Register constructor probe, refusing use from a lifecycle callback.
 * RU: Зарегистрировать проверку конструктора, отклоняя вызов из инициализации. */
void publish(void *, const uint8_t *, FREContext, uint32_t *count, const FRENamedFunction **table)
{
    FREObject out = 0;
    probe.lifecycle = FRENewObject(name("Array"),0,0,&out,0) == FRE_ILLEGAL_STATE;
    static const FRENamedFunction entry = {name("create"),0,create};
    *count = 1;
    *table = &entry;
}


/* EN: Supply initializer. RU: Выдать инициализатор. */
void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = 0;
    *init = publish;
    *finish = 0;
}


/* [GC:] EN: Inspect native returned storage after callback tokens expire.
 * RU: Проверить нативное хранилище после истечения токенов обработчика. */
bool returned(const FVM_Value &out)
{
    CHECK(out.type == FVM_VALUE_OBJECT && out.object->resource_kind == FVM_RESOURCE_ARRAY);
    FVM_Object &array = *out.object;
    CHECK(array.resource_result.number == 6 && array.indexed.size() == 6);
    const FVM_Value *text = array.indexed.get(0);
    const FVM_Value *plain = array.indexed.get(2);
    const FVM_Value *sparse = array.indexed.get(3);
    CHECK(text && text->type == FVM_VALUE_STRING && text->string_size == sizeof(sample)-1 &&
        !std::memcmp(text->string,sample,sizeof(sample)-1));
    CHECK(plain && plain->type == FVM_VALUE_OBJECT && sparse && sparse->type == FVM_VALUE_OBJECT);
    CHECK(sparse->object->resource_result.number == 4294967295.0 && sparse->object->indexed.size() == 1);
    CHECK(sparse->object->indexed.get(0xfffffffeUL)->object == plain->object);
    const FVM_Value *byte = array.indexed.get(4);
    CHECK(byte);
    fvm_avm2::ByteArray *data = fvm_avm2::byte_array(probe.owner,*byte);
    CHECK(data && data->position == 3 && data->encoding == 3 && data->little && data->data.size() == 3 &&
        data->data[0] == 1 && data->data[1] == 2 && data->data[2] == 3);
    const FVM_Value *bitmap = array.indexed.get(5);
    CHECK(bitmap && bitmap->type == FVM_VALUE_OBJECT);
    FVM_BitmapState *pixels = fvm_bitmap_pixels(bitmap->object);
    CHECK(pixels && pixels->width == 2 && pixels->height == 3 && pixels->transparent &&
        pixels->pixels.size() == 24 && pixels->pixels[0] == 255 && pixels->pixels[1] == 17 &&
        pixels->pixels[2] == 0 && pixels->pixels[3] == 170 && pixels->pixels[4] == 52 &&
        pixels->pixels[5] == 86 && pixels->pixels[6] == 120 && pixels->pixels[7] == 18);
    return true;
}


/* [GC:] EN: Run constructor calls through the actual AIR SWF guest Function.
 * RU: Вызвать конструкторы через настоящую Function гостя AIR SWF. */
bool run(FVM_Context *owner, FVM_ExecutionMode mode)
{
    const avm2_test::Bytes swf = film(51);
    FVM_Object *root = 0, *fn = 0;
    FVM_FREExtension *extension = 0;
    FVM_FREContext *instance = 0;
    CHECK(fvm_execution_set_mode(owner,mode,0) == FVM_OK);
    CHECK(fvm_air_load_memory(owner,FVM_AIR_51,&swf[0],swf.size()) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK && fvm_swf_root(owner,&root) == FVM_OK);
    CHECK(fvm_movieclip_advance(owner,root,1) == FVM_OK);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    FVM_Value klass;
    CHECK(plan && fvm_avm2::builtin_class(*plan,fvm_avm2::NativeByteArray,klass) == FVM_OK);
    klass.object->resource_result = number(0);
    klass.object->resource_result_valid = true;
    CHECK(fvm_fre_extension_open(owner,initialize,0,&extension) == FVM_OK);
    CHECK(fvm_fre_context_create(extension,0,&instance) == FVM_OK && probe.lifecycle);
    CHECK(fvm_fre_context_function(instance,"create",6,&fn) == FVM_OK);
    FVM_Value args[3], out;
    args[0] = object(fn);
    fvm_value_undefined(args+1);
    CHECK(fvm_avm2::new_byte_array(owner,3,args[2]) == FVM_OK);
    FVM_ObjectRootScope keep(owner,args[2].object);
    CHECK(guest(root,Direct,args,out) == FVM_OK && probe.valid && returned(out));
    CHECK(guest(root,Direct,args,out) == FVM_OK && probe.valid && returned(out));
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(owner,&stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    CHECK(fvm_fre_context_dispose(instance) == FVM_OK && fvm_fre_extension_close(extension) == FVM_OK);
    return true;
}


/* [GC:] EN: Test direct root collection and exact budget without guest code.
 * RU: Проверить сборщик корней и точный бюджет без гостевого кода. */
bool direct(FVM_Context *owner, unsigned scenario)
{
    CHECK(fvm_standard_install(owner) == FVM_OK);
    FVM_Value result;
    probe.short_budget = scenario == 2 || (scenario >= 6 && !(scenario%2));
    CHECK(fvm_fre_invoke(owner,&probe,scenario >= 13 ? matrix_budget : scenario >= 11 ? derived_budget : scenario >= 9 ? geometry_call_budget :
        scenario >= 7 ? geometry_budget : scenario >= 5 ? bitmap_budget : scenario ? budget : create,0,0,0,&result) == FVM_OK && probe.valid);
    if (!scenario)
    {
        CHECK(returned(result));
    }
    else if (probe.short_budget)
    {
        CHECK(result.type == FVM_VALUE_NULL);
    }
    else if (scenario == 13)
    {
        CHECK(result.type == FVM_VALUE_OBJECT && result.object->resource_kind == FVM_RESOURCE_AVM2_MATRIX);
    }
    else if (scenario == 11)
    {
        CHECK(result.type == FVM_VALUE_OBJECT && result.object->resource_kind == FVM_RESOURCE_POINT);
    }
    else if (scenario == 7 || scenario == 9)
    {
        CHECK(result.type == FVM_VALUE_OBJECT && result.object->resource_kind == FVM_RESOURCE_RECTANGLE);
        CHECK(result.object->prototype && result.object->properties.get("x")->number == 0);
    }
    else if (scenario == 5)
    {
        CHECK(result.type == FVM_VALUE_OBJECT);
        FVM_BitmapState *pixels = fvm_bitmap_pixels(result.object);
        CHECK(pixels && pixels->width == 1 && pixels->height == 1 && pixels->pixels.size() == 4 &&
            pixels->pixels[0] == 255 && pixels->pixels[3] == 255);
    }
    else
    {
        CHECK(result.type == FVM_VALUE_OBJECT && result.object->resource_result.number == 1 &&
            result.object->indexed.get(0)->type == FVM_VALUE_NULL);
    }
    return true;
}
}


/* EN: Independent contexts, direct tests and both execution engines.
 * RU: Независимые контексты, прямые тесты и два движка исполнения. */
int main()
{
    FREObject out = 0;
    if (FRENewObject(name("Array"),0,0,&out,0) != FRE_WRONG_THREAD)
    {
        return 1;
    }
    for (unsigned i = 0; i < 15; ++i)
    {
        if (i == 4 && !fvm_jit_available())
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
        if (i == 1 || i == 2)
        {
            config.memory_limit_bytes = 3*sizeof(FVM_Value)-(i == 2 ? 1U : 0U);
        }
        if (i == 5 || i == 6)
        {
            config.memory_limit_bytes = 3*sizeof(FVM_Value)+4U-(i == 6 ? 1U : 0U);
        }
        if (i == 7 || i == 8)
        {
            config.memory_limit_bytes = 6*sizeof(FVM_Value)-(i == 8 ? 1U : 0U);
        }
        if (i >= 9)
        {
            const unsigned cells = i < 11 ? 12 : i < 13 ? 10 : 16;
            config.memory_limit_bytes = cells*sizeof(FVM_Value)-(i%2 ? 0U : 1U);
        }
        if (fvm_runtime_create(&config,&runtime) != FVM_OK || fvm_context_create(runtime,&owner) != FVM_OK)
        {
            return 1;
        }
        probe.owner = owner;
        const bool ok = i < 3 || i >= 5 ? direct(owner,i) : run(owner,i == 3 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT);
        fvm_context_destroy(owner);
        fvm_runtime_destroy(runtime);
        std::printf("FRE constructors %u %s\n",i,ok ? "PASS" : "FAIL");
        if (!ok)
        {
            return 1;
        }
    }
    return 0;
}
