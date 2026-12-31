/* Copyright (c) 2026 bhgv
 * [GC:] EN: Construct trusted native Object and Array instances in a live
 * FRE callback, without resolving guest globals or executing constructors.
 * RU: Создавать встроенные Object и Array в действующем вызове FRE,
 * не разрешая глобальные имена гостя и не выполняя его конструкторы.
 */
#include "fre_collections.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include "flashvm/fre.h"
#include <cmath>

namespace
{
using fvm_fre::Frame;


/* EN: Match an exact bounded UTF-8 class name; never resolve guest classes.
 * RU: Сопоставить точное ограниченное имя UTF-8 без поиска классов гостя. */
FREResult select_class(const uint8_t *name, bool &array)
{
    size_t length = 0;
    while (length <= FVM_FRE_NAME_LIMIT && name[length])
    {
        ++length;
    }
    const char *bytes = reinterpret_cast<const char *>(name);
    if (!length || length > FVM_FRE_NAME_LIMIT || fvm_utf8_validate(bytes, length, 0) != FVM_UTF8_OK)
    {
        return FRE_INVALID_ARGUMENT;
    }
    array = length == 5 && !std::memcmp(bytes, "Array", 5);
    return array || (length == 6 && !std::memcmp(bytes, "Object", 6)) ? FRE_OK : FRE_NO_SUCH_NAME;
}


/* [GC:] EN: Validate all tokens and reserve logical stored cells before any
 * allocation or publication. Sparse length does not allocate missing cells.
 * RU: Проверить все токены и бюджет ячеек до выделения и публикации.
 * Разреженная длина не выделяет отсутствующих ячеек. */
FREResult prepare(Frame &frame, FVM_ExecutionWorkScope &work, bool array, uint32_t argc,
    FREObject argv[], unsigned long &length, bool &sparse, size_t &payload)
{
    const size_t root_cost = 2U*sizeof(FVM_Value);
    if (frame.available < root_cost)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const FVM_Value *first = argc ? frame.find(argv[0]) : 0;
    if (argc && !first)
    {
        return FRE_INVALID_OBJECT;
    }
    if (!array)
    {
        if (argc > 1 || (first && first->type != FVM_VALUE_NULL))
        {
            return FRE_INVALID_ARGUMENT;
        }
        return fvm_fre_collections::result(work.step());
    }
    if (argc == 1 && first->type == FVM_VALUE_NUMBER)
    {
        const double n = first->number;
        if (!(n >= 0 && n <= 4294967295.0 && std::floor(n) == n))
        {
            return FRE_INVALID_ARGUMENT;
        }
        length = static_cast<unsigned long>(n);
        sparse = true;
        return fvm_fre_collections::result(work.step());
    }
    const size_t available = frame.available-root_cost;
    if (argc > available/sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    payload = static_cast<size_t>(argc)*sizeof(FVM_Value);
    for (uint32_t i = 0; i < argc; ++i)
    {
        const FVM_Value *value = frame.find(argv[i]);
        if (!value)
        {
            return FRE_INVALID_OBJECT;
        }
        if (work.step() != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        if (value->type == FVM_VALUE_STRING)
        {
            const size_t remaining = available-payload;
            if (value->string_size >= remaining)
            {
                return FRE_INSUFFICIENT_MEMORY;
            }
            payload += value->string_size+1U;
        }
    }
    length = argc;
    return FRE_OK;
}


/* [GC:] EN: Allocate trusted storage, root it while copying own Array cells,
 * and publish one retained handle. No caller output changes on error.
 * RU: Выделить доверенное хранилище, удержать при копировании ячеек Array
 * и опубликовать один токен с корнем. При отказе выходы не меняются. */
FREResult construct(Frame &frame, FVM_ExecutionWorkScope &work, bool array, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    unsigned long length = 0;
    bool sparse = false;
    size_t payload = 0;
    const FREResult checked = prepare(frame, work, array, argc, argv, length, sparse, payload);
    if (checked != FRE_OK)
    {
        return checked;
    }
    FVM_Object *object = 0;
    FVM_Result status = work.step();
    if (status == FVM_OK)
    {
        status = array ? fvm_array_create_like(frame.owner, 0, length, &object, true) :
            fvm_object_create(frame.owner, &object);
    }
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    FVM_ObjectRootScope root(frame.owner, object);
    if (!array)
    {
        object->resource_kind = FVM_RESOURCE_OBJECT;
        object->prototype = frame.owner->object_builtin_prototype;
    }
    else if (!sparse)
    {
        for (uint32_t i = 0; i < argc; ++i)
        {
            status = work.step();
            if (status == FVM_OK)
            {
                status = fvm_array_store_own(frame.owner, object, i, *frame.find(argv[i]));
            }
            if (status != FVM_OK)
            {
                return fvm_fre_collections::result(status);
            }
        }
    }
    const FREResult stored = frame.store(fvm_movieclip_storage::object(object), out, true);
    if (stored == FRE_OK)
    {
        frame.available -= payload;
    }
    return stored;
}
}


/* [GC:] EN/RU: Contract/Договор — fre_values.h. */
extern "C" FREResult FRENewObject(const uint8_t *className, uint32_t argc, FREObject argv[],
    FREObject *object, FREObject *thrownException)
{
    (void)thrownException;
    Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    if (frame->acquired || !frame->owner)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!className || !object || (argc && !argv))
    {
        return FRE_INVALID_ARGUMENT;
    }
    bool array = false;
    const FREResult selected = select_class(className, array);
    if (selected != FRE_OK)
    {
        return selected;
    }
    if (array ? !frame->owner->array_builtin_prototype : !frame->owner->object_builtin_prototype)
    {
        return FRE_ILLEGAL_STATE;
    }
    try
    {
        FVM_ExecutionWorkScope work(frame->owner);
        return construct(*frame, work, array, argc, argv, object);
    }
    catch (const std::bad_alloc &)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    catch (...)
    {
        return FRE_ILLEGAL_STATE;
    }
}
