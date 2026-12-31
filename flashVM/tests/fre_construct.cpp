/* Copyright (c) 2026 bhgv
 * [GC:] EN: Test trusted FRE constructors, callback roots, sparse arrays and
 * exact budget boundaries through private dispatch and AIR SWF51 guest calls.
 * RU: Проверить встроенные конструкторы FRE, корни вызова, разреженные массивы
 * и границы бюджета через закрытый вызов и AIR SWF51.
 */
#include "native_module/guest.hpp"
#include "../src/capi/fre_values_private.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/standard/movieclip_storage.hpp"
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


/* [GC:] EN: Check error outputs, sparse length and packed values, restoring
 * the independent root even after an explicit collection in private dispatch.
 * RU: Проверить выходы отказа, разреженную длину и элементы; удержать корень
 * даже при явном сборщике в закрытом вызове. */
bool exercise(uint32_t argc, FREObject argv[], FREObject &out)
{
    FREObject sentinel = reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1));
    FREObject result = sentinel, exception = sentinel;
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
    FREObject items[] = {text,0,obj,sparse};
    CHECK(FRENewObject(name("Array"),4,items,&out,&exception) == FRE_OK && exception == sentinel);
    if (!argc)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    CHECK(FREGetArrayLength(out,&length) == FRE_OK && length == 4);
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
    CHECK(array.resource_result.number == 4 && array.indexed.size() == 4);
    const FVM_Value *text = array.indexed.get(0);
    const FVM_Value *plain = array.indexed.get(2);
    const FVM_Value *sparse = array.indexed.get(3);
    CHECK(text && text->type == FVM_VALUE_STRING && text->string_size == sizeof(sample)-1 &&
        !std::memcmp(text->string,sample,sizeof(sample)-1));
    CHECK(plain && plain->type == FVM_VALUE_OBJECT && sparse && sparse->type == FVM_VALUE_OBJECT);
    CHECK(sparse->object->resource_result.number == 4294967295.0 && sparse->object->indexed.size() == 1);
    CHECK(sparse->object->indexed.get(0xfffffffeUL)->object == plain->object);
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
    probe.short_budget = scenario == 2;
    CHECK(fvm_fre_invoke(owner,&probe,scenario ? budget : create,0,0,0,&result) == FVM_OK && probe.valid);
    if (!scenario)
    {
        CHECK(returned(result));
    }
    else if (probe.short_budget)
    {
        CHECK(result.type == FVM_VALUE_NULL);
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
    for (unsigned i = 0; i < 5; ++i)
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
        if (fvm_runtime_create(&config,&runtime) != FVM_OK || fvm_context_create(runtime,&owner) != FVM_OK)
        {
            return 1;
        }
        probe.owner = owner;
        const bool ok = i < 3 ? direct(owner,i) : run(owner,i == 3 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT);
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
