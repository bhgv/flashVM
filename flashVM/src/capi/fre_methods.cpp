/* Copyright (c) 2027 bhgv
 * [GC:] EN: Dispatch the first exact native FRE method subset, sharing the
 * AVM2 integer method table, endian codec and transactional ByteArray resize.
 * RU: Первый точный набор методов FRE с общей таблицей AVM2, кодеком endian
 * и транзакционным изменением размера ByteArray.
 */
#include "fre_collections.hpp"
#include "../avm2/byte_array_integer.hpp"
#include "../avm2/byte_array_shared.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/numeric_constants.h"
#include "flashvm/fre.h"
#include <cmath>

namespace
{
using fvm_fre::Frame;
using fvm_avm2::ByteArray;
using fvm_avm2::ByteArrayIntegerMethod;


/* EN: Convert only exact Boolean or signed/unsigned 32-bit Number to bits.
 * No object conversion. The byte codec truncates to the declared field width.
 * RU: Преобразовать только точное Boolean или 32-битное знаковое/беззнаковое
 * Number в биты. Без приведения объекта; кодек берёт младшие байты поля. */
bool exact_bits(const ByteArrayIntegerMethod &method, const FVM_Value &value, uint64_t &bits)
{
    if (method.boolean)
    {
        if (value.type != FVM_VALUE_BOOLEAN)
        {
            return false;
        }
        bits = value.boolean ? 1U : 0U;
        return true;
    }
    if (value.type != FVM_VALUE_NUMBER)
    {
        return false;
    }
    const double n = value.number;
    if (!(n >= (method.signed_word ? FVM_INT32_MIN_NUMBER : 0.0) &&
        n <= (method.signed_word ? FVM_INT32_MAX_NUMBER : FVM_UINT32_MAX_NUMBER) && std::floor(n) == n))
    {
        return false;
    }
    bits = static_cast<uint32_t>(n < 0 ? n+FVM_UINT32_MODULUS : n);
    return true;
}


/* [GC:] EN: Peek the complete field, prepare any result token before moving
 * the cursor. A short read or exhausted token budget publishes nothing.
 * RU: Прочитать целое поле без сдвига, подготовить токен результата, затем
 * сдвинуть курсор. При коротком чтении или исчерпании бюджета — без записи. */
FREResult read(Frame &frame, ByteArray &bytes, const ByteArrayIntegerMethod &method,
    FREObject *out)
{
    uint64_t bits = 0;
    {
        fvm_avm2::ByteArrayReadAccess access(bytes);
        if (method.width > access.available())
        {
            return FRE_ILLEGAL_STATE;
        }
        bits = fvm_avm2::read_byte_word(access.data().begin()+bytes.position,method.width,bytes.little);
    }
    if (out)
    {
        FVM_Value value;
        fvm_avm2::decode_byte_integer(method,bits,value);
        const FREResult result = frame.store(value,out);
        if (result != FRE_OK)
        {
            return result;
        }
    }
    bytes.position += method.width;
    return FRE_OK;
}


/* [GC:] EN: Check complete destination and remaining callback growth budget.
 * Use the shared native size/work limit, then write one field. An allocation
 * failure leaves data and position; no output token needed for a void method.
 * RU: Проверить всю цель и остаток бюджета роста. Использовать общий нативный
 * лимит размера/работы, затем записать поле. Отказ выделения не меняет данные
 * и курсор; для void токен результата не нужен. */
FREResult write(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes,
    const ByteArrayIntegerMethod &method, const FVM_Value &value, FREObject *out)
{
    uint64_t bits = 0;
    if (!exact_bits(method,value,bits))
    {
        return FRE_TYPE_MISMATCH;
    }
    const size_t limit = fvm_avm2::byte_array_limit(frame.owner);
    if (method.width > limit || bytes.position > limit-method.width)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const size_t end = bytes.position+method.width;
    const size_t prior = bytes.data.size();
    const size_t growth = end > prior ? end-prior : 0;
    if (growth > frame.available)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    fvm_avm2::ByteArrayWriteAccess access(bytes);
    if (growth)
    {
        const FVM_Result status = access.resize(frame.owner,work,end);
        if (status != FVM_OK)
        {
            return fvm_fre_collections::result(status);
        }
    }
    fvm_avm2::write_byte_word(access.data().begin()+bytes.position,method.width,bytes.little,bits);
    bytes.position = end;
    frame.available -= growth;
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}


/* EN: Recognize a native method without dispatching own alternate descriptors
 * or a prototype chain. Complete ByteArray instances normally have no prototype.
 * RU: Распознать встроенный метод без вызова альтернативных дескрипторов или
 * цепочки прототипов. Обычные полные ByteArray не имеют прототипа. */
bool direct_method(const FVM_Object &object, const char *name)
{
    return !object.prototype && !object.metatable && !object.properties.get(name) &&
        !object.accessors.get_entry(name) && !object.watchers.get_entry(name) &&
        object.methods.find(name) == object.methods.end();
}
}


/* [GC:] EN/RU: Contract/Договор — flashvm/fre_values.h. */
extern "C" FREResult FRECallObjectMethod(FREObject object, const uint8_t *methodName,
    uint32_t argc, FREObject argv[], FREObject *out, FREObject *thrownException)
{
    (void)thrownException;
    Frame *frame = fvm_fre::current;
    if (!frame)
    {
        return FRE_WRONG_THREAD;
    }
    if (!frame->owner || frame->acquired)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!methodName || (argc && !argv))
    {
        return FRE_INVALID_ARGUMENT;
    }
    const FVM_Value *entry = frame->find(object);
    if (!entry)
    {
        return FRE_INVALID_OBJECT;
    }
    ByteArray *bytes = fvm_avm2::byte_array(frame->owner,*entry);
    if (!bytes)
    {
        return FRE_TYPE_MISMATCH;
    }
    if (bytes->shared() || bytes->read_end != static_cast<size_t>(-1) || bytes->domain_subscribed())
    {
        return FRE_ILLEGAL_STATE;
    }
    size_t length = 0;
    while (length <= FVM_FRE_NAME_LIMIT && methodName[length])
    {
        ++length;
    }
    const char *name = reinterpret_cast<const char *>(methodName);
    if (!length || length > FVM_FRE_NAME_LIMIT || fvm_utf8_validate(name,length,0) != FVM_UTF8_OK)
    {
        return FRE_INVALID_ARGUMENT;
    }
    try
    {
        FVM_Value key;
        fvm_value_string(&key,name);
        ByteArrayIntegerMethod method;
        if (!fvm_avm2::byte_array_integer_method(key,method) || !direct_method(*entry->object,name))
        {
            return FRE_NO_SUCH_NAME;
        }
        if (argc != (method.input ? 0U : 1U))
        {
            return FRE_INVALID_ARGUMENT;
        }
        const FVM_Value *value = argc ? frame->find(argv[0]) : 0;
        if (argc && !value)
        {
            return FRE_INVALID_OBJECT;
        }
        FVM_ExecutionWorkScope work(frame->owner);
        if (work.step() != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
        return method.input ? read(*frame,*bytes,method,out) : write(*frame,work,*bytes,method,*value,out);
    }
    catch (const std::bad_alloc &)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
}
