/* Copyright (c) 2026 bhgv
 * [GC:] EN: Source-built AIR guest sees FRE data property edits; check
 * callback token lifetime, descriptor refusal and exact root/copy budgets.
 * RU: AIR-гость из исходников видит правки FRE; проверка срока токенов,
 * отказа дескрипторов и точных бюджетов корней/копий.
 */
#include "native_module/guest.hpp"
#include "../src/capi/fre_values_private.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/air.h"
#include "flashvm/execution_mode.h"
#include "flashvm/fre.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/property.h"
#include <cstdio>
#include <cstring>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"FRE properties:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

const uint8_t sample[] = {'A',0,'B',0}; /* Counted string / Строка с внутренним нулём. */
const uint8_t invalid[] = {0xc0,0x80,0}; /* Invalid UTF-8 / Неверный UTF-8. */

enum Mode
{
    Guest, /* Interpreter or JIT / Интерпретатор или JIT. */
    Root, /* Explicit collection / Явная сборка. */
    Enough, /* Exact root budget / Точный бюджет корня. */
    Short /* One byte too little / Недостаёт байта. */
};


struct Probe
{
    FVM_Context *owner; /* Borrowed context / Заимствованный контекст. */
    FREObject stale; /* Earlier callback token / Предыдущий токен. */
    Mode mode; /* Current scenario / Текущая проверка. */
    unsigned accessorCalls; /* Actual descriptor calls / Вызовы дескриптора. */
    bool valid; /* Callback completed / Обработчик выполнен. */
};
Probe probe = {0,0,Guest,0,false}; /* Current owner / Владелец. */


/* EN: Convert a constant test name to the public FRE byte type.
 * RU: Преобразовать тестовое имя к публичному типу байтов FRE. */
const uint8_t *name(const char *text)
{
    return reinterpret_cast<const uint8_t *>(text);
}


/* EN: Read a local property as Number and compare. / RU: Сверить число свойства. */
bool read_number(FREObject token, const char *key, double wanted)
{
    FREObject value = 0;
    double actual = -99;
    CHECK(FREGetObjectProperty(token,name(key),&value,0) == FRE_OK);
    CHECK(FREGetObjectAsDouble(value,&actual) == FRE_OK && actual == wanted);
    return true;
}


/* [GC:] EN: Exercise exact own data, numeric slots, Unicode, readonly and
 * accessor refusals. The optional exception output is never written.
 * RU: Точные свои данные, индексные ячейки, Unicode, readonly и отказ
 * accessors. Необязательный выход исключения не записывается. */
bool edit_properties(FREObject token)
{
    FREObject result = token, exception = token;
    FREObjectType kind = FRE_TYPE_OBJECT;
    CHECK(read_number(token,"score",7) && read_number(token,"5",15));
    CHECK(read_number(token,"readonly",17) && read_number(token,"\xd0\xb8\xd0\xbc\xd1\x8f",19));
    CHECK(FREGetObjectProperty(token,name("absent"),&result,&exception) == FRE_NO_SUCH_NAME);
    CHECK(result == token && exception == token);
    CHECK(FREGetObjectProperty(token,name("toString"),&result,0) == FRE_NO_SUCH_NAME);
    CHECK(FREGetObjectProperty(token,name("__proto__"),&result,0) == FRE_NO_SUCH_NAME);
    CHECK(FREGetObjectProperty(token,invalid,&result,0) == FRE_INVALID_ARGUMENT);
    uint8_t over[FVM_FRE_NAME_LIMIT + 2U];
    std::memset(over,'x',sizeof(over));
    over[sizeof(over)-1U] = 0;
    CHECK(FREGetObjectProperty(token,over,&result,0) == FRE_INVALID_ARGUMENT && result == token);
    over[FVM_FRE_NAME_LIMIT] = 0;
    CHECK(FREGetObjectProperty(token,over,&result,0) == FRE_OK);
    CHECK(FREGetObjectType(result,&kind) == FRE_OK && kind == FRE_TYPE_NULL);
    result = token;
    CHECK(FREGetObjectProperty(token,name("score"),0,0) == FRE_INVALID_ARGUMENT);
    CHECK(FREGetObjectProperty(token,name("accessor"),&result,&exception) == FRE_ILLEGAL_STATE);
    CHECK(FRESetObjectProperty(token,name("accessor"),0,&exception) == FRE_ILLEGAL_STATE);
    CHECK(result == token && exception == token && !probe.accessorCalls);
    CHECK(FREGetObjectProperty(token,name("watched"),&result,0) == FRE_ILLEGAL_STATE);
    CHECK(FRESetObjectProperty(token,name("watched"),0,0) == FRE_ILLEGAL_STATE);
    CHECK(FRESetObjectProperty(token,name("readonly"),0,0) == FRE_READ_ONLY);
    CHECK(FRESetObjectProperty(token,name("absent"),0,0) == FRE_NO_SUCH_NAME);
    CHECK(FRESetObjectProperty(token,name("score"),reinterpret_cast<FREObject>(static_cast<uintptr_t>(-1)),0) == FRE_INVALID_OBJECT);
    CHECK(FREGetObjectProperty(token,name("undefined"),&result,0) == FRE_OK && result);
    FREObjectType type = FRE_TYPE_OBJECT;
    CHECK(FREGetObjectType(result,&type) == FRE_INVALID_OBJECT && type == FRE_TYPE_OBJECT);
    CHECK(FREGetObjectProperty(token,name("nullable"),&result,0) == FRE_OK && !result);
    FREObject value = 0;
    CHECK(FRENewObjectFromInt32(42,&value) == FRE_OK);
    CHECK(FRESetObjectProperty(token,name("score"),value,0) == FRE_OK && read_number(token,"score",42));
    CHECK(FRESetObjectProperty(token,name("5"),value,0) == FRE_OK && read_number(token,"5",42));
    CHECK(FRENewObjectFromUTF8(sizeof(sample),sample,&value) == FRE_OK);
    CHECK(FRESetObjectProperty(token,name("text"),value,0) == FRE_OK);
    CHECK(FREGetObjectProperty(token,name("text"),&result,0) == FRE_OK);
    uint32_t length = 0;
    const uint8_t *text = 0;
    CHECK(FREGetObjectAsUTF8(result,&length,&text) == FRE_OK && length == sizeof(sample) &&
        !std::memcmp(text,sample,sizeof(sample)));
    CHECK(FREGetObjectProperty(token,name("bytes"),&result,0) == FRE_OK);
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(result,&view) == FRE_OK);
    CHECK(FREGetObjectProperty(token,name("score"),&value,0) == FRE_ILLEGAL_STATE);
    CHECK(FRESetObjectProperty(token,name("score"),0,0) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseByteArray(result) == FRE_OK);
    return true;
}


/* [GC:] EN: Extract nested Object, detach its only normal edge, optionally
 * collect, and read its property. Budget scenarios only extract.
 * RU: Извлечь вложенный Object, снять единственную обычную ссылку, при
 * необходимости собрать мусор и прочитать свойство. Для бюджета лишь чтение. */
bool nested(FREObject parent, FREObject &result)
{
    FREObject child = parent;
    const FREResult expected = probe.mode == Short ? FRE_INSUFFICIENT_MEMORY : FRE_OK;
    CHECK(FREGetObjectProperty(parent,name("child"),&child,0) == expected);
    if (probe.mode == Short)
    {
        CHECK(child == parent);
        return true;
    }
    FREObjectType type = FRE_TYPE_NULL;
    CHECK(FREGetObjectType(child,&type) == FRE_OK && type == FRE_TYPE_OBJECT);
    if (probe.mode == Enough)
    {
        result = child;
        return true;
    }
    CHECK(FRESetObjectProperty(parent,name("child"),0,0) == FRE_OK);
    if (probe.mode == Root)
    {
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
    }
    CHECK(read_number(child,"score",23));
    result = child;
    return true;
}


/* EN: Registered callback entry; return extracted object or original.
 * RU: Вход зарегистрированного обработчика; вернуть вложенный или исходный. */
FREObject edit(FREContext, void *, uint32_t argc, FREObject argv[])
{
    probe.valid = false;
    FREObjectType type = FRE_TYPE_NULL;
    if (argc != 1 || FREGetObjectType(argv[0],&type) != FRE_OK || type != FRE_TYPE_OBJECT ||
        (probe.stale && FREGetObjectType(probe.stale,&type) != FRE_INVALID_OBJECT))
    {
        return 0;
    }
    FREObject result = argv[0];
    probe.stale = argv[0];
    probe.valid = (probe.mode != Guest || edit_properties(argv[0])) && nested(argv[0],result);
    return probe.valid ? result : 0;
}


/* EN: Publish the trusted callback. RU: Опубликовать доверенный обработчик. */
void publish(void *, const uint8_t *, FREContext, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {name("edit"),0,edit};
    *count = 1;
    *table = &entry;
}


/* EN: Return the local init entry. RU: Выдать локальный init. */
void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = 0;
    *init = publish;
    *finish = 0;
}


/* EN: Any descriptor invocation is an unexpected side effect.
 * RU: Любой вызов дескриптора — неожиданный побочный эффект. */
FVM_Result getter(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    ++probe.accessorCalls;
    fvm_value_number(out,999);
    return FVM_OK;
}


/* [GC:] EN: Allocate exactly the Object layout used by AVM2 data literals.
 * RU: Выделить точную разметку Object, используемую литералами AVM2. */
FVM_Result plain(FVM_Context *owner, FVM_Object **out)
{
    const FVM_Result status = fvm_object_create(owner,out);
    if (status == FVM_OK)
    {
        (*out)->resource_kind = FVM_RESOURCE_OBJECT;
        (*out)->prototype = owner->object_builtin_prototype;
    }
    return status;
}


/* [GC:] EN: Root parent while constructing its ordinary child and fields.
 * RU: Удерживать parent при создании обычного child и полей. */
bool seed(FVM_Context *owner, FVM_Object *parent, FVM_Object *&child, bool complete)
{
    CHECK(plain(owner,&child) == FVM_OK);
    parent->properties.set("child",object(child));
    child->properties.set("score",number(23));
    if (!complete)
    {
        return true;
    }
    FVM_Value undefined, nullValue, bytes;
    fvm_value_undefined(&undefined);
    fvm_value_undefined(&nullValue);
    nullValue.type = FVM_VALUE_NULL;
    parent->properties.set("score",number(7));
    parent->properties.set("readonly",number(17));
    parent->properties.set("\xd0\xb8\xd0\xbc\xd1\x8f",number(19));
    parent->properties.set("undefined",undefined);
    parent->properties.set("nullable",nullValue);
    parent->properties.set("text",nullValue);
    char maximum[FVM_FRE_NAME_LIMIT + 1U];
    std::memset(maximum,'x',sizeof(maximum));
    maximum[FVM_FRE_NAME_LIMIT] = 0;
    parent->properties.set(maximum,nullValue);
    parent->properties.set("watched",number(31));
    parent->watchers["watched"] = child;
    parent->indexed.set(5,number(15));
    CHECK(fvm_object_set_property_flags(owner,parent,"readonly",FVM_PROPERTY_READ_ONLY,0) == FVM_OK);
    CHECK(fvm_object_define_accessor_rooted(owner,parent,"accessor",getter,0,0,0) == FVM_OK);
    CHECK(fvm_avm2::new_byte_array(owner,3,bytes) == FVM_OK);
    parent->properties.set("bytes",bytes);
    return true;
}


/* [GC:] EN: Run the native callback from a source-built AIR SWF51 using
 * the actual selected VM engine, then verify the stored result.
 * RU: Вызвать обработчик из AIR SWF51 в выбранной VM, проверить хранилище. */
bool guest_test(FVM_Context *owner, FVM_ExecutionMode mode)
{
    const avm2_test::Bytes movie = film(51);
    FVM_Object *root = 0, *fn = 0, *parent = 0, *child = 0;
    FVM_FREExtension *extension = 0;
    FVM_FREContext *instance = 0;
    CHECK(fvm_execution_set_mode(owner,mode,0) == FVM_OK);
    CHECK(fvm_air_load_memory(owner,FVM_AIR_51,&movie[0],movie.size()) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK && fvm_swf_root(owner,&root) == FVM_OK);
    CHECK(fvm_movieclip_advance(owner,root,1) == FVM_OK);
    CHECK(fvm_fre_extension_open(owner,initialize,0,&extension) == FVM_OK);
    CHECK(fvm_fre_context_create(extension,0,&instance) == FVM_OK);
    CHECK(fvm_fre_context_function(instance,"edit",4,&fn) == FVM_OK);
    for (unsigned i = 0; i < 2; ++i)
    {
        CHECK(plain(owner,&parent) == FVM_OK);
        FVM_ObjectRootScope keep(owner,parent);
        CHECK(seed(owner,parent,child,true));
        FVM_Value args[3], out;
        args[0] = object(fn);
        fvm_value_undefined(args+1);
        args[2] = object(parent);
        CHECK(guest(root,Direct,args,out) == FVM_OK && probe.valid &&
            out.type == FVM_VALUE_OBJECT && out.object == child);
        CHECK(parent->properties.get("score")->number == 42 && parent->indexed.get(5)->number == 42);
        CHECK(parent->properties.get("readonly")->number == 17 && !parent->properties.get("absent"));
        CHECK(parent->properties.get("child")->type == FVM_VALUE_NULL && !probe.accessorCalls);
        const FVM_Value *stored = parent->properties.get("text");
        CHECK(stored && stored->type == FVM_VALUE_STRING && fvm_value_string_size(stored) == sizeof(sample)-1 &&
            !std::memcmp(stored->string,sample,sizeof(sample)-1));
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


/* [GC:] EN: Explicit GC and two exact callback budget boundaries.
 * RU: Явная сборка и две точные границы бюджета обработчика. */
bool direct(FVM_Context *owner, Mode mode)
{
    CHECK(fvm_standard_install(owner) == FVM_OK);
    FVM_Object *parent = 0, *child = 0;
    CHECK(plain(owner,&parent) == FVM_OK);
    FVM_ObjectRootScope keep(owner,parent);
    CHECK(seed(owner,parent,child,false));
    if (mode == Enough || mode == Short)
    {
        owner->runtime->config.memory_limit_bytes = sizeof(FREObject) + 3U * sizeof(FVM_Value) -
            (mode == Short ? 1U : 0U);
    }
    FVM_Value input = object(parent), output;
    CHECK(fvm_fre_invoke(owner,&probe,edit,0,1,&input,&output) == FVM_OK && probe.valid);
    CHECK(output.type == FVM_VALUE_OBJECT && output.object == (mode == Short ? parent : child));
    if (mode == Root)
    {
        CHECK(fvm_gc_collect(owner,0) == FVM_OK);
        for (size_t i = 0; i < owner->objects.size(); ++i)
        {
            CHECK(owner->objects[i] != child);
        }
    }
    return true;
}
}


/* EN: Run independent contexts, both actual execution engines, and a call
 * without an active frame. RU: Независимые контексты, оба движка и вызов без кадра. */
int main()
{
    FREObject value = 0;
    if (FREGetObjectProperty(0,name("x"),&value,0) != FRE_WRONG_THREAD ||
        FRESetObjectProperty(0,name("x"),0,0) != FRE_WRONG_THREAD)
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
        if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config,&runtime) != FVM_OK ||
            fvm_context_create(runtime,&owner) != FVM_OK)
        {
            return 1;
        }
        const Mode modes[] = {Root,Enough,Short,Guest,Guest};
        probe.owner = owner;
        probe.mode = modes[i];
        const bool ok = i < 3 ? direct(owner,modes[i]) :
            guest_test(owner,i == 3 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT);
        fvm_context_destroy(owner);
        fvm_runtime_destroy(runtime);
        std::printf("FRE properties %u %s\n",i,ok ? "PASS" : "FAIL");
        if (!ok)
        {
            return 1;
        }
    }
    return 0;
}
