/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert VM values to invocation-local FRE tokens. Strings
 * are copied into callback storage, then retained by the VM on successful return.
 * RU: Преобразовать значения VM в локальные токены FRE. Строки копируются
 * в память вызова, при успешном возврате результат сохраняется в VM.
 */
#include "fre_frame.hpp"
#include "flashvm/utf8.h"
#include "../core/runtime.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../../ports/channel_sync.h"
#include <cstring>
#include <new>

namespace fvm_fre
{
FVM_FRE_TLS Frame *current = 0; /* Callback frame / Кадр обработчика. */


/* EN: Read the smaller nonzero bound on owner before any possible detach.
 * RU: Считать меньший ненулевой лимит owner до возможного отключения VM. */
size_t budget_for(const FVM_Context *owner)
{
    const unsigned long configured = owner->runtime->config.memory_limit_bytes;
    return configured && configured < FVM_FRE_VALUE_BUDGET ?
        static_cast<size_t>(configured) : static_cast<size_t>(FVM_FRE_VALUE_BUDGET);
}
}

using fvm_fre::Frame;
using fvm_fre::Activation;
using fvm_fre::current;


namespace
{
uintptr_t last_token = 0; /* Shared, protected by registry lock / Общий, под блокировкой реестра. */
}


/* EN: Reserve a process-local nonzero token. Return zero on exhaustion.
 * Keep the lock only while changing the counter, never across native code.
 * RU: Выдать ненулевой локальный токен процесса, при исчерпании вернуть ноль.
 * Блокировка защищает лишь счётчик и не охватывает нативный вызов. */
uintptr_t fvm_fre_next_token()
{
    fvm_port_registry_lock();
    const uintptr_t token = last_token == static_cast<uintptr_t>(-1) ? 0 : ++last_token;
    fvm_port_registry_unlock();
    return token;
}


namespace
{


/* EN: Validate a required output and inspect object in this thread. Set
 * found only for the requested primitive type. No scripted coercion.
 * RU: Проверить обязательный выход output и object в данном потоке. Записать
 * found лишь для запрошенного типа type. Без скриптового преобразования. */
FREResult read_as(FREObject object, const void *output, FVM_ValueType type, const FVM_Value *&found)
{
    if (!current)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_view())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!output)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = current->find(object);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    if (entry->type != type)
    {
        return FRE_TYPE_MISMATCH;
    }
    found = entry;
    return FRE_OK;
}
}


/* EN: Report the current object type in objectType without coercion.
 * RU: Записать точный тип object в objectType без преобразования. */
extern "C" FREResult FREGetObjectType(FREObject object, FREObjectType *objectType)
{
    if (!current)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_view())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!objectType)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = current->find(object);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    switch (entry->type)
    {
        case FVM_VALUE_OBJECT:
            if (fvm_fre::bitmap_argument(current->owner, *entry))
            {
                *objectType = FRE_TYPE_BITMAPDATA;
            }
            else if (fvm_fre::byte_argument(current->owner, *entry))
            {
                *objectType = FRE_TYPE_BYTEARRAY;
            }
            else
            {
                const FREObjectType type = fvm_fre::collection_type(current->owner, *entry);
                if (type == FRE_TYPE_OBJECT && !fvm_fre::plain_argument(current->owner, *entry) &&
                    !fvm_fre::geometry_fields(current->owner, *entry) &&
                    !fvm_fre::color_argument(current->owner, *entry) &&
                    !fvm_fre::instance_argument(current->owner,*entry) &&
                    !fvm_fre::error_argument(current->owner,*entry) &&
                    !fvm_fre::date_argument(current->owner, *entry) &&
                    !fvm_fre::spatial_argument(current->owner, *entry) &&
                    !fvm_fre::matrix_argument(current->owner, *entry))
                {
                    return FRE_INVALID_OBJECT;
                }
                *objectType = type;
            }
            break;
        case FVM_VALUE_NULL:
            *objectType = FRE_TYPE_NULL;
            break;
        case FVM_VALUE_NUMBER:
            *objectType = FRE_TYPE_NUMBER;
            break;
        case FVM_VALUE_BOOLEAN:
            *objectType = FRE_TYPE_BOOLEAN;
            break;
        case FVM_VALUE_STRING:
            *objectType = FRE_TYPE_STRING;
            break;
        default:
            return FRE_INVALID_OBJECT;
    }
    return FRE_OK;
}


/* EN: Return Number object as double in value after handle validation.
 * RU: После проверки дескриптора вернуть Number из object в value как double. */
extern "C" FREResult FREGetObjectAsDouble(FREObject object, double *value)
{
    const FVM_Value *entry = 0;
    const FREResult status = read_as(object, value, FVM_VALUE_NUMBER, entry);
    if (status == FRE_OK)
    {
        *value = entry->number;
    }
    return status;
}


/* EN: Publish value as a local Number token in object on success.
 * RU: При успехе записать value как локальный токен Number в object. */
extern "C" FREResult FRENewObjectFromDouble(double value, FREObject *object)
{
    if (!current)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_view())
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Value input;
    fvm_value_number(&input, value);
    return current->store(input, object);
}


/* EN: Return Boolean object as zero or one in value on success.
 * RU: При успехе вернуть Boolean из object в value как ноль или единицу. */
extern "C" FREResult FREGetObjectAsBool(FREObject object, uint32_t *value)
{
    const FVM_Value *entry = 0;
    const FREResult status = read_as(object, value, FVM_VALUE_BOOLEAN, entry);
    if (status == FRE_OK)
    {
        *value = entry->boolean ? 1U : 0U;
    }
    return status;
}


/* EN: Store a Boolean for nonzero value in the output handle object.
 * RU: Создать в object Boolean по признаку ненулевого value. */
extern "C" FREResult FRENewObjectFromBool(uint32_t value, FREObject *object)
{
    if (!current)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_view())
    {
        return FRE_ILLEGAL_STATE;
    }
    FVM_Value input;
    fvm_value_boolean(&input, value != 0);
    return current->store(input, object);
}


/* EN: Return borrowed String bytes from object in value and their terminated
 * length. Both outputs survive failure unchanged.
 * RU: Вернуть заимствованные байты String из object в value, в length длину
 * с терминатором. Ошибка сохраняет оба выхода. */
extern "C" FREResult FREGetObjectAsUTF8(FREObject object, uint32_t *length, const uint8_t **value)
{
    const FVM_Value *entry = 0;
    const FREResult status = read_as(object, length ? value : 0, FVM_VALUE_STRING, entry);
    if (status == FRE_OK)
    {
        *length = static_cast<uint32_t>(entry->string_size + 1);
        *value = reinterpret_cast<const uint8_t *>(entry->string);
    }
    return status;
}


/* EN: Require length bytes at value ending in NUL. Copy the preceding bytes
 * to object as a counted String after validating UTF-8.
 * RU: Требовать length байтов value с конечным нулём. После проверки UTF-8
 * скопировать предшествующие байты в object как String заданной длины. */
extern "C" FREResult FRENewObjectFromUTF8(uint32_t length, const uint8_t *value, FREObject *object)
{
    if (!current)
    {
        return FRE_WRONG_THREAD;
    }
    if (fvm_fre::holding_view())
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!object || !value || !length)
    {
        return FRE_INVALID_ARGUMENT;
    }
    if (current->available < sizeof(FVM_Value) || length > current->available - sizeof(FVM_Value))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    if (value[length - 1])
    {
        return FRE_INVALID_ARGUMENT;
    }
    FVM_Value input;
    fvm_value_undefined(&input);
    input.type = FVM_VALUE_STRING;
    input.string = reinterpret_cast<const char *>(value);
    input.string_size = length - 1;
    return current->store(input, object);
}


/* [GC:] EN: Invoke function with borrowed ctx and function_data on owner.
 * Copy primitives and borrow caller-rooted resources in argc argv. Retain the result
 * before local handles expire. Publish only successful results to out.
 * RU: Вызвать function с заимствованными ctx и function_data у owner.
 * Из argc аргументов argv копировать примитивы и заимствовать ресурсы. Сохранить результат
 * до истечения токенов. Публиковать в out только при успехе. */
FVM_Result fvm_fre_invoke(FVM_Context *owner, FREContext ctx, FREFunction function,
    void *function_data, unsigned int argc, const FVM_Value *argv, FVM_Value *out)
{
    if (!owner || !ctx || !function || !out || (argc && !argv) || current ||
        owner->destroying || owner->gc_releasing || owner->gc_collecting)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t budget = fvm_fre::budget_for(owner);
    if (argc > budget / sizeof(FREObject))
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        Frame frame(budget - argc * sizeof(FREObject), owner);
        FVM_ValueVectorRootScope roots(owner, frame.retained.values());
        roots.publish(frame.retained.references());
        fvm_detail::vector<FREObject> args(argc);
        for (unsigned i = 0; i < argc; ++i)
        {
            if (fvm_validate_value(owner, argv + i) != FVM_OK)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const FREResult status = frame.store(argv[i], &args[i]);
            if (status != FRE_OK)
            {
                if (status == FRE_INSUFFICIENT_MEMORY)
                {
                    return FVM_OUT_OF_MEMORY;
                }
                return status == FRE_ILLEGAL_STATE ? FVM_ERROR : FVM_UNSUPPORTED;
            }
        }
        FREObject result;
        {
            Activation active(frame);
            result = function(ctx, function_data, static_cast<uint32_t>(argc), args.begin());
        }
        if (frame.acquired)
        {
            return FVM_ERROR;
        }
        const FVM_Value *entry = frame.find(result);
        if (!entry)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Value retained = *entry;
        const FVM_Result status = fvm_native_result(owner, FVM_OK, &retained);
        if (status == FVM_OK)
        {
            *out = retained;
        }
        return status;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        return FVM_ERROR;
    }
}
