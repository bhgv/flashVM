/* Copyright (c) 2026 bhgv
 * [GC:] EN: Convert primitive VM values to invocation-local FRE tokens. Strings
 * are copied into callback storage, then retained by the VM on successful return.
 * RU: Преобразовать примитивы VM в локальные токены FRE. Строки копируются
 * в память вызова, при успешном возврате результат сохраняется в VM.
 */
#include "fre_values_private.hpp"
#include "flashvm/utf8.h"
#include "../core/runtime.hpp"
#include "../../ports/channel_sync.h"
#include <cstring>
#include <new>

namespace
{
typedef fvm_detail::map<uintptr_t, FVM_Value> Values; /* Per-call values / Значения вызова. */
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


/* [GC:] EN: Own independent primitive snapshots for one callback. The null
 * value has no token and can be returned directly by native code.
 * RU: Владеть независимыми снимками примитивов одного вызова. Для null
 * токен не нужен, нативный код может вернуть нулевой указатель. */
struct Frame
{
    Values values;        /* Owned primitive entries / Собственные записи примитивов. */
    FVM_Value null_value; /* AS null / Значение null AS. */
    size_t available;     /* Remaining logical bytes / Остаток бюджета в байтах. */


    /* EN: Prepare the null sentinel and remaining budget after argv charges.
     * RU: Подготовить значение null и остаток бюджета после учёта argv. */
    explicit Frame(size_t budget) : available(budget)
    {
        fvm_value_undefined(&null_value);
        null_value.type = FVM_VALUE_NULL;
    }


    /* EN: Drop all string copies on both normal and exceptional exits.
     * RU: Освободить копии строк при обычном выходе и при исключении. */
    ~Frame()
    {
        for (Values::iterator it = values.begin(); it != values.end(); ++it)
        {
            if (it->second.type == FVM_VALUE_STRING)
            {
                delete[] it->second.string;
            }
        }
    }


    /* EN: Resolve the object token by identity only. No caller-supplied
     * pointer is dereferenced. A missing entry indicates an invalid handle.
     * RU: Найти object только по номеру, не разыменовывая указатель извне.
     * Отсутствие записи означает недействительный дескриптор. */
    const FVM_Value *find(FREObject object) const
    {
        if (!object)
        {
            return &null_value;
        }
        Values::const_iterator it = values.find(reinterpret_cast<uintptr_t>(object));
        return it == values.end() ? 0 : &it->second;
    }


    /* EN: Copy primitive input to a fresh local token in out. Reserve counted
     * string storage with its own NUL. Keep out unchanged on any failure.
     * RU: Скопировать примитив input в новый токен out. Для строки сохранить
     * отдельный конечный ноль. При любой ошибке out остаётся прежним. */
    FREResult store(const FVM_Value &input, FREObject *out)
    {
        if (!out)
        {
            return FRE_INVALID_ARGUMENT;
        }
        if (input.type == FVM_VALUE_NULL)
        {
            *out = 0;
            return FRE_OK;
        }
        if (available < sizeof(FVM_Value))
        {
            return FRE_INSUFFICIENT_MEMORY;
        }
        FVM_Value value;
        size_t bytes = 0;
        if (input.type == FVM_VALUE_BOOLEAN)
        {
            fvm_value_boolean(&value, input.boolean != 0);
        }
        else if (input.type == FVM_VALUE_NUMBER)
        {
            fvm_value_number(&value, input.number);
        }
        else if (input.type == FVM_VALUE_STRING)
        {
            const size_t size = fvm_value_string_size(&input);
            if (size >= available - sizeof(FVM_Value))
            {
                return FRE_INSUFFICIENT_MEMORY;
            }
            if (fvm_utf8_validate(input.string, size, 0) != FVM_UTF8_OK)
            {
                return FRE_INVALID_ARGUMENT;
            }
            fvm_value_undefined(&value);
            value.type = FVM_VALUE_STRING;
            value.string_size = size;
            bytes = size + 1;
        }
        else
        {
            return FRE_TYPE_MISMATCH;
        }
        const uintptr_t token = fvm_fre_next_token();
        if (!token)
        {
            return FRE_ILLEGAL_STATE;
        }
        char *copy = 0;
        try
        {
            if (bytes)
            {
                copy = new char[bytes];
                std::memcpy(copy, input.string, bytes - 1);
                copy[bytes - 1] = 0;
                value.string = copy;
            }
            values[token] = value;
        }
        catch (...)
        {
            delete[] copy;
            return FRE_INSUFFICIENT_MEMORY;
        }
        available -= sizeof(FVM_Value) + bytes;
        *out = reinterpret_cast<FREObject>(token);
        return FRE_OK;
    }

  private:

    /* EN: Disable copying owned string buffers. RU: Запретить копирование владельца строк. */
    Frame(const Frame &);


    /* EN: Disable assignment of the owning frame. RU: Запретить присваивание владельца строк. */
    Frame &operator=(const Frame &);
};

FVM_FRE_TLS Frame *current = 0; /* Active callback on this thread / Текущий вызов потока. */


/* EN: Publish the frame to the callback thread only during native execution.
 * RU: Открыть кадр потоку вызова только на время выполнения нативного кода. */
struct Activation
{
    /* EN: Expose the borrowed frame after the reentry check.
     * RU: Установить заимствованный frame после проверки повторного входа. */
    explicit Activation(Frame &frame)
    {
        current = &frame;
    }


    /* EN: Clear the thread slot even on exceptions from the callback.
     * RU: Очистить слот потока и при исключениях обработчика. */
    ~Activation()
    {
        current = 0;
    }
};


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
 * Copy argc argv primitives, isolate callback failures and retain the result
 * before local handles expire. Publish only successful results to out.
 * RU: Вызвать function с заимствованными ctx и function_data у owner.
 * Скопировать argc примитивов argv, перехватить ошибки и сохранить результат
 * до истечения токенов. Публиковать в out только при успехе. */
FVM_Result fvm_fre_invoke(FVM_Context *owner, FREContext ctx, FREFunction function,
    void *function_data, unsigned int argc, const FVM_Value *argv, FVM_Value *out)
{
    if (!owner || !ctx || !function || !out || (argc && !argv) || current ||
        owner->destroying || owner->gc_releasing || owner->gc_collecting)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned long configured = owner->runtime->config.memory_limit_bytes;
    const size_t budget = configured && configured < FVM_FRE_VALUE_BUDGET ?
        static_cast<size_t>(configured) : static_cast<size_t>(FVM_FRE_VALUE_BUDGET);
    if (argc > budget / sizeof(FREObject))
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        Frame frame(budget - argc * sizeof(FREObject));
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
