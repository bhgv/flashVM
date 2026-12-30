/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise sparse Array, exact typed Vector writes, nested handle
 * lifetime and bounded allocation through real AIR guest FRE callbacks.
 * RU: Проверить разреженный Array, типизированный Vector, время жизни
 * вложенных дескрипторов и бюджет через настоящие вызовы AIR FRE.
 */
#include "native_module/guest.hpp"
#include "../src/capi/fre_values_private.hpp"
#include "../src/avm2/vector_value.hpp"
#include "../src/avm2/byte_array.hpp"
#include "../src/standard/base_state.hpp"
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

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"FRE collections:%d: %s\n",__LINE__,#test); return false; } } while (0)

namespace
{
using fvm_movieclip_storage::object;
using fvm_movieclip_storage::number;

enum Scenario
{
    ArrayEdit, /* Sparse read and write / Разреженное чтение и запись. */
    VectorEdit, /* Integer vector / Целочисленный Vector. */
    FixedVector, /* Fixed length / Фиксированная длина. */
    ReferenceVector, /* Exact nested types / Точные вложенные типы. */
    Root, /* Retained nested object / Удерживаемый вложенный объект. */
    BudgetEnough, /* Boundary with root / Граница с корнем. */
    BudgetShort, /* One byte too few / Недостаёт байта. */
    VectorBudget, /* Growth refusal / Отказ увеличения. */
    Descriptor /* Readonly slots and length / Атрибуты только для чтения. */
};
struct Probe
{
    FVM_Context *owner; /* Borrowed owner / Заимствованный владелец. */
    FVM_Object *child; /* Borrowed expected resource / Ожидаемый ресурс. */
    Scenario action; /* Current exercise / Текущая проверка. */
    FREObject stale; /* Earlier callback token / Токен прошлого вызова. */
    bool valid; /* Callback result / Результат проверки. */
};
Probe probe = {0, 0, ArrayEdit, 0, false}; /* Current test owner / Владелец теста. */
const uint8_t text[] = {'A', 0, 'B', 0}; /* Counted string / Строка с внутренним нулём. */


/* EN: Read numeric cell and compare with expected; fail independently on each SDK error.
 * RU: Прочитать числовую ячейку, сравнить с ожидаемой; отдельно проверять ошибки. */
bool cell_number(FREObject array, uint32_t index, double expected)
{
    FREObject value = 0;
    double got = -999;
    CHECK(FREGetArrayElementAt(array,index,&value) == FRE_OK);
    CHECK(FREGetObjectAsDouble(value,&got) == FRE_OK && got == expected);
    return true;
}


/* [GC:] EN: Test sparse holes, explicit null, high index and truncation.
 * RU: Проверить пропуски, явный null, большой индекс и усечение. */
bool edit_array(FREObject array)
{
    uint32_t length = 99;
    CHECK(FREGetArrayLength(array,&length) == FRE_OK && length == 4);
    CHECK(cell_number(array,0,12));
    FREObject null_cell = array;
    CHECK(FREGetArrayElementAt(array,2,&null_cell) == FRE_OK && !null_cell);
    FREObject hole = 0;
    FREObjectType type = FRE_TYPE_ARRAY;
    CHECK(FREGetArrayElementAt(array,1,&hole) == FRE_OK && hole && hole != array);
    CHECK(FREGetObjectType(hole,&type) == FRE_INVALID_OBJECT && type == FRE_TYPE_ARRAY);
    CHECK(FRESetArrayElementAt(array,0,hole) == FRE_INVALID_OBJECT && cell_number(array,0,12));
    CHECK(FREGetArrayElementAt(array,9,&hole) == FRE_OK && hole);
    CHECK(FREGetObjectType(hole,&type) == FRE_INVALID_OBJECT);
    FREObject bytes = 0;
    CHECK(FREGetArrayElementAt(array,3,&bytes) == FRE_OK && bytes);
    CHECK(FREGetObjectType(bytes,&type) == FRE_OK && type == FRE_TYPE_BYTEARRAY);
    FREByteArray view = {0,0};
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK);
    length = 42;
    CHECK(FREGetArrayLength(array,&length) == FRE_ILLEGAL_STATE && length == 42);
    CHECK(FRESetArrayLength(array,0) == FRE_ILLEGAL_STATE);
    CHECK(FREGetArrayElementAt(array,0,&hole) == FRE_ILLEGAL_STATE);
    CHECK(FRESetArrayElementAt(array,0,0) == FRE_ILLEGAL_STATE);
    CHECK(FREReleaseByteArray(bytes) == FRE_OK);
    FREObject string = 0, num = 0;
    CHECK(FRENewObjectFromUTF8(sizeof(text),text,&string) == FRE_OK);
    CHECK(FRESetArrayElementAt(array,0,string) == FRE_OK);
    CHECK(FRENewObjectFromInt32(88,&num) == FRE_OK);
    CHECK(FRESetArrayElementAt(array,0xfffffffeU,num) == FRE_OK);
    CHECK(FREGetArrayLength(array,&length) == FRE_OK && length == 0xffffffffU);
    CHECK(cell_number(array,0xfffffffeU,88));
    CHECK(FRESetArrayElementAt(array,0xffffffffU,num) == FRE_INVALID_ARGUMENT);
    CHECK(FRESetArrayLength(array,3) == FRE_OK);
    CHECK(FREGetArrayLength(array,&length) == FRE_OK && length == 3);
    CHECK(FREGetArrayElementAt(array,3,&hole) == FRE_OK && hole && FREGetObjectType(hole,&type) == FRE_INVALID_OBJECT);
    CHECK(FREAcquireByteArray(bytes,&view) == FRE_OK && FREReleaseByteArray(bytes) == FRE_OK);
    return true;
}


/* EN: Test typed range, fixed vector refusal, default initialization and append.
 * RU: Проверить типы, отказ изменения фиксированной длины, инициализацию и добавление. */
bool edit_vector(FREObject vector, bool fixed)
{
    uint32_t length = 0;
    CHECK(FREGetArrayLength(vector,&length) == FRE_OK && length == 2);
    CHECK(cell_number(vector,0,0));
    FREObject out = vector;
    CHECK(FREGetArrayElementAt(vector,2,&out) == FRE_INVALID_ARGUMENT && out == vector);
    FREObject fraction = 0, negative = 0, wrong = 0;
    CHECK(FRENewObjectFromDouble(2.5,&fraction) == FRE_OK);
    CHECK(FRENewObjectFromInt32(-13,&negative) == FRE_OK);
    CHECK(FRENewObjectFromBool(1,&wrong) == FRE_OK);
    CHECK(FRESetArrayElementAt(vector,0,fraction) == FRE_TYPE_MISMATCH);
    CHECK(FRESetArrayElementAt(vector,0,wrong) == FRE_TYPE_MISMATCH);
    CHECK(FRESetArrayElementAt(vector,0,0) == FRE_TYPE_MISMATCH);
    CHECK(cell_number(vector,0,0));
    CHECK(FRESetArrayElementAt(vector,0,negative) == FRE_OK && cell_number(vector,0,-13));
    CHECK(FRESetArrayElementAt(vector,3,negative) == FRE_INVALID_ARGUMENT);
    if (fixed)
    {
        CHECK(FRESetArrayLength(vector,2) == FRE_READ_ONLY);
        CHECK(FRESetArrayLength(vector,1) == FRE_READ_ONLY);
        CHECK(FRESetArrayElementAt(vector,2,negative) == FRE_READ_ONLY);
        return true;
    }
    CHECK(FRESetArrayElementAt(vector,2,negative) == FRE_OK && cell_number(vector,2,-13));
    CHECK(FRESetArrayLength(vector,5) == FRE_OK && cell_number(vector,4,0));
    CHECK(FRESetArrayLength(vector,1) == FRE_OK);
    CHECK(FREGetArrayLength(vector,&length) == FRE_OK && length == 1);
    return true;
}


/* [GC:] EN: Verify exact nested Vector type, null append and retained child.
 * RU: Проверить точную специализацию вложенного Vector, null и удержание вложенного объекта. */
bool edit_reference(FREObject vector)
{
    FREObject child = 0, wrong = 0;
    FREObjectType type;
    CHECK(FREGetArrayElementAt(vector,0,&child) == FRE_OK);
    CHECK(FREGetObjectType(child,&type) == FRE_OK && type == FRE_TYPE_VECTOR);
    CHECK(FREGetArrayElementAt(vector,1,&wrong) == FRE_OK && !wrong);
    CHECK(FRENewObjectFromUint32(42,&wrong) == FRE_OK);
    CHECK(FRESetArrayElementAt(vector,1,wrong) == FRE_TYPE_MISMATCH);
    CHECK(FRESetArrayElementAt(vector,1,child) == FRE_OK);
    CHECK(FRESetArrayElementAt(vector,2,0) == FRE_OK);
    CHECK(FRESetArrayLength(vector,0) == FRE_OK && cell_number(child,0,0));
    CHECK(FRESetArrayElementAt(vector,0,child) == FRE_OK);
    return true;
}


/* [GC:] EN: Read nested object, detach its only ordinary edge, collect,
 * and use the exact same handle. In direct budget cases do not mutate.
 * RU: Прочитать вложенный объект, удалить единственную обычную ссылку,
 * собрать мусор и использовать тот же токен. В тесте бюджета не менять Array. */
bool extract(FREObject array, FREObject &out)
{
    FREObject child = array;
    const bool enough = probe.action != BudgetShort;
    CHECK(FREGetArrayElementAt(array,0,&child) == (enough ? FRE_OK : FRE_INSUFFICIENT_MEMORY));
    if (!enough)
    {
        CHECK(child == array);
        out = array;
        return true;
    }
    CHECK(child && child != array);
    if (probe.action == Root)
    {
        CHECK(FRESetArrayLength(array,0) == FRE_OK);
        CHECK(fvm_gc_collect(probe.owner,0) == FVM_OK);
        bool alive = false;
        for (size_t i = 0; i < probe.owner->objects.size(); ++i)
        {
            alive = alive || probe.owner->objects[i] == probe.child;
        }
        CHECK(alive);
    }
    uint32_t length = 0;
    CHECK(FREGetArrayLength(child,&length) == FRE_OK && length == 7);
    out = child;
    return true;
}


/* EN: Check complete refusal of writes and length truncation through flags.
 * RU: Проверить полный отказ записи и усечения из-за атрибутов. */
bool descriptor(FREObject array)
{
    uint32_t length = 0;
    CHECK(FREGetArrayElementAt(array,0,0) == FRE_INVALID_ARGUMENT);
    CHECK(FRESetArrayElementAt(array,0,0) == FRE_READ_ONLY);
    CHECK(FRESetArrayLength(array,0) == FRE_READ_ONLY);
    CHECK(FRESetArrayLength(array,5) == FRE_READ_ONLY);
    CHECK(FREGetArrayLength(array,&length) == FRE_OK && length == 1);
    return cell_number(array,0,77);
}


/* EN: Dispatch the current test, checking stale handle and argument outputs.
 * RU: Запустить текущую проверку, проверить устаревшие токены и выходы. */
FREObject edit(FREContext, void *, uint32_t argc, FREObject argv[])
{
    probe.valid = false;
    if (argc != 1)
    {
        return 0;
    }
    FREObject array = argv[0], out = array;
    FREObjectType type = FRE_TYPE_NULL;
    if (FREGetObjectType(array,&type) != FRE_OK ||
        (probe.stale && FREGetObjectType(probe.stale,&type) != FRE_INVALID_OBJECT))
    {
        return 0;
    }
    probe.stale = array;
    switch (probe.action)
    {
    case ArrayEdit:
        probe.valid = type == FRE_TYPE_ARRAY && edit_array(array);
        break;
    case VectorEdit:
    case FixedVector:
        probe.valid = type == FRE_TYPE_VECTOR && edit_vector(array,probe.action == FixedVector);
        break;
    case ReferenceVector:
        probe.valid = type == FRE_TYPE_VECTOR && edit_reference(array);
        break;
    case VectorBudget:
        probe.valid = type == FRE_TYPE_VECTOR && FRESetArrayLength(array,2) == FRE_INSUFFICIENT_MEMORY;
        break;
    case Descriptor:
        probe.valid = type == FRE_TYPE_ARRAY && descriptor(array);
        break;
    default:
        probe.valid = type == FRE_TYPE_ARRAY && extract(array,out);
        break;
    }
    return probe.valid ? out : 0;
}


/* EN: Publish probe callback. RU: Опубликовать обработчик проверки. */
void publish(void *, const uint8_t *, FREContext, uint32_t *count, const FRENamedFunction **table)
{
    static const FRENamedFunction entry = {reinterpret_cast<const uint8_t *>("edit"), 0, edit};
    *count = 1;
    *table = &entry;
}


/* EN: Provide initializer. RU: Выдать инициализатор. */
void initialize(void **data, FREContextInitializer *init, FREContextFinalizer *finish)
{
    *data = 0;
    *init = publish;
    *finish = 0;
}


/* [GC:] EN: Call real AVM2 guest Function with rooted collection argument.
 * RU: Вызвать настоящую функцию гостя AVM2 с удерживаемой коллекцией. */
bool call(FVM_Object *root, FVM_Object *fn, const FVM_Value &input, Scenario action)
{
    FVM_Value args[3], out;
    args[0] = object(fn);
    fvm_value_undefined(args+1);
    args[2] = input;
    probe.action = action;
    FVM_ObjectRootScope keep(root->owner,input.object);
    CHECK(guest(root,Direct,args,out) == FVM_OK && probe.valid);
    CHECK(out.type == FVM_VALUE_OBJECT && out.object == input.object);
    return true;
}


/* [GC:] EN: Construct independent collection inputs and inspect actual storage
 * after the guest entry, not only the values read by the FRE adapter.
 * RU: Собрать независимые входы и проверить настоящее хранилище после гостя,
 * не только результаты чтения через FRE. */
bool guest_cases(FVM_Context *owner, FVM_Object *root, FVM_Object *fn)
{
    FVM_Object *array = 0;
    FVM_Value bytes, null_value;
    CHECK(fvm_array_create_like(owner,0,4,&array,true) == FVM_OK);
    FVM_ObjectRootScope keep(owner,array);
    CHECK(fvm_avm2::new_byte_array(owner,3,bytes) == FVM_OK);
    fvm_value_undefined(&null_value);
    null_value.type = FVM_VALUE_NULL;
    CHECK(fvm_array_store_own(owner,array,0,number(12)) == FVM_OK);
    CHECK(fvm_array_store_own(owner,array,2,null_value) == FVM_OK);
    CHECK(fvm_array_store_own(owner,array,3,bytes) == FVM_OK);
    CHECK(call(root,fn,object(array),ArrayEdit));
    const FVM_Value *item = array->indexed.get(0);
    CHECK(array->resource_result.number == 3 && array->indexed.size() == 2 &&
        item && item->type == FVM_VALUE_STRING && fvm_value_string_size(item) == sizeof(text)-1 &&
        !std::memcmp(item->string,text,sizeof(text)-1));
    for (unsigned fixed = 0; fixed < 2; ++fixed)
    {
        FVM_Value value;
        CHECK(new_vector(owner,VectorIntType,2,fixed != 0,value) == FVM_OK);
        CHECK(call(root,fn,value,fixed ? FixedVector : VectorEdit));
        const VectorValue *v = vector_value(owner,value);
        CHECK(v && v->elements.size() == (fixed ? 2U : 1U) && v->elements[0].number == -13);
    }
    FVM_Value outer, inner;
    CHECK(new_vector(owner,VectorNestedIntType,2,false,outer) == FVM_OK);
    FVM_ObjectRootScope outer_root(owner,outer.object);
    CHECK(new_vector(owner,VectorIntType,1,false,inner) == FVM_OK);
    VectorValue *v = vector_value(owner,outer);
    v->elements.set(0,inner);
    CHECK(call(root,fn,outer,ReferenceVector));
    CHECK(v->elements.size() == 1 && v->elements[0].object == inner.object);
    FVM_Object *readonly = 0;
    CHECK(fvm_array_create_like(owner,0,1,&readonly,true) == FVM_OK);
    FVM_ObjectRootScope readonly_root(owner,readonly);
    CHECK(fvm_array_store_own(owner,readonly,0,number(77)) == FVM_OK);
    CHECK(fvm_object_set_property_flags(owner,readonly,"0",FVM_PROPERTY_READ_ONLY,0) == FVM_OK);
    CHECK(fvm_object_set_property_flags(owner,readonly,"length",FVM_PROPERTY_READ_ONLY,0) == FVM_OK);
    return call(root,fn,object(readonly),Descriptor);
}


/* [GC:] EN: Exercise full AIR 51 admission and actual guest execution modes.
 * RU: Проверить допуск AIR 51 и действительные режимы гостя. */
bool run(FVM_Context *owner, FVM_ExecutionMode mode)
{
    const avm2_test::Bytes movie = film(51);
    FVM_Object *root = 0, *fn = 0;
    FVM_FREExtension *extension = 0;
    FVM_FREContext *instance = 0;
    CHECK(fvm_execution_set_mode(owner,mode,0) == FVM_OK);
    CHECK(fvm_air_load_memory(owner,FVM_AIR_51,&movie[0],movie.size()) == FVM_OK);
    CHECK(fvm_standard_install(owner) == FVM_OK && fvm_swf_root(owner,&root) == FVM_OK);
    CHECK(fvm_movieclip_advance(owner,root,1) == FVM_OK);
    CHECK(fvm_fre_extension_open(owner,initialize,0,&extension) == FVM_OK);
    CHECK(fvm_fre_context_create(extension,0,&instance) == FVM_OK);
    CHECK(fvm_fre_context_function(instance,"edit",4,&fn) == FVM_OK);
    CHECK(guest_cases(owner,root,fn));
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    CHECK(fvm_execution_get_stats(owner,&stats) == FVM_OK);
    CHECK(mode == FVM_EXECUTION_JIT ? stats.native_entries && !stats.fallbacks :
        stats.interpreter_entries && !stats.native_entries);
    CHECK(fvm_fre_context_dispose(instance) == FVM_OK);
    CHECK(fvm_fre_extension_close(extension) == FVM_OK);
    return true;
}


/* [GC:] EN: Direct private dispatch permits an explicit GC during extraction.
 * With a reduced budget check exact retained root cost and growth rejection.
 * RU: Прямой закрытый вызов допускает явный GC при извлечении. С малым
 * бюджетом проверить точный расход корня и отказ увеличения. */
bool direct(FVM_Context *owner, Scenario action)
{
    FVM_Value input, out;
    probe.action = action;
    if (action == VectorBudget)
    {
        CHECK(new_vector(owner,VectorIntType,1,false,input) == FVM_OK);
        FVM_ObjectRootScope keep(owner,input.object);
        CHECK(fvm_fre_invoke(owner,&probe,edit,0,1,&input,&out) == FVM_OK && probe.valid);
        CHECK(vector_value(owner,input)->elements.size() == 1);
        return true;
    }
    FVM_Object *array = 0, *child = 0;
    CHECK(fvm_array_create_like(owner,0,1,&array,true) == FVM_OK);
    FVM_ObjectRootScope keep(owner,array);
    CHECK(fvm_array_create_like(owner,0,7,&child,true) == FVM_OK);
    CHECK(fvm_array_store_own(owner,array,0,object(child)) == FVM_OK);
    probe.child = child;
    input = object(array);
    CHECK(fvm_fre_invoke(owner,&probe,edit,0,1,&input,&out) == FVM_OK && probe.valid);
    CHECK(out.object == (action == BudgetShort ? array : child));
    if (action == Root)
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


/* EN: Execute independent owner contexts and both guest modes.
 * RU: Запустить независимые контексты и оба режима гостя. */
int main()
{
    uint32_t length = 9;
    if (FREGetArrayLength(0,&length) != FRE_WRONG_THREAD || length != 9 ||
        FRESetArrayLength(0,0) != FRE_WRONG_THREAD)
    {
        return 1;
    }
    for (unsigned i = 0; i < 6; ++i)
    {
        if (i == 5 && !fvm_jit_available())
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
            config.memory_limit_bytes = sizeof(FREObject)+3*sizeof(FVM_Value)-(i == 2 ? 1U : 0U);
        }
        if (i == 3)
        {
            config.memory_limit_bytes = sizeof(FREObject)+sizeof(FVM_Value);
        }
        if (fvm_runtime_create(&config,&runtime) != FVM_OK || fvm_context_create(runtime,&owner) != FVM_OK)
        {
            return 1;
        }
        probe.owner = owner;
        const Scenario scenarios[] = {Root,BudgetEnough,BudgetShort,VectorBudget};
        const bool ok = i < 4 ? direct(owner,scenarios[i]) :
            run(owner,i == 4 ? FVM_EXECUTION_INTERPRETER : FVM_EXECUTION_JIT);
        fvm_context_destroy(owner);
        fvm_runtime_destroy(runtime);
        std::printf("FRE collections %u %s\n",i,ok ? "PASS" : "FAIL");
        if (!ok)
        {
            return 1;
        }
    }
    return 0;
}
