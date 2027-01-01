/* Copyright (c) 2027 bhgv
 * [GC:] EN: Dispatch the native FRE field methods, sharing the
 * AVM2 ByteArray method table, endian codec and transactional ByteArray resize.
 * RU: Встроенные методы полей FRE с общей таблицей AVM2, кодеком endian
 * и транзакционным изменением размера ByteArray.
 */
#include "fre_collections.hpp"
#include "fre_matrix.hpp"
#include "fre_date.hpp"
#include "fre_bitmap_members.hpp"
#include "../avm2/geometry_queries.hpp"
#include "../standard/geometry_state.hpp"
#include "fre_geometry_access.hpp"
#include "../avm2/byte_array_integer.hpp"
#include "../avm2/byte_array_codec.hpp"
#include "../avm2/abc_ids.h"
#include "../avm2/core_members.hpp"
#include <algorithm>
#include "../avm2/byte_array_fields.hpp"
#include "../avm2/byte_array_ids.h"
#include "../avm2/byte_array_shared.hpp"
#include "../avm2/byte_array_transfer.hpp"
#include "../avm2/amf3.hpp"
#include "../standard/shared/sol.hpp"
#include "../core/execution_work_scope.hpp"
#include "flashvm/fre.h"
#include <cstring>

namespace
{
using fvm_fre::Frame;
using fvm_avm2::ByteArray;
namespace fields = fvm_avm2::byte_fields;


/* EN: Accept only a matching primitive. Floating fields use the same
 * binary32 narrowing and binary64 storage as ordinary AVM2 methods.
 * RU: Принимать только подходящий примитив. Округление binary32 и запись
 * binary64 совпадают со штатными методами AVM2. */
bool exact_bits(const fields::Member &method, const FVM_Value &value, uint64_t &bits)
{
    if (method.codec == fields::Boolean)
    {
        if (value.type != FVM_VALUE_BOOLEAN)
        {
            return false;
        }
        bits = value.boolean ? 1U : 0U;
        return true;
    }
    if (method.codec == fields::Float || method.codec == fields::Double)
    {
        if (value.type != FVM_VALUE_NUMBER)
        {
            return false;
        }
        bits = fields::encode_number(method.codec, value.number);
        return true;
    }
    uint32_t word = 0;
    if (!fvm_avm2::exact_byte_integer(value, method.codec == fields::Signed, word))
    {
        return false;
    }
    bits = word;
    return true;
}


#include "fre_method_text.inc"


/* [GC:] EN: Peek the complete field, prepare any result token before moving
 * the cursor. A short read or exhausted token budget publishes nothing.
 * RU: Прочитать целое поле без сдвига, подготовить токен результата, затем
 * сдвинуть курсор. При коротком чтении или исчерпании бюджета — без записи. */
FREResult read(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes,
    const fields::Member &method, const FVM_Value *value, FREObject *out)
{
    if (!method.width)
    {
        return read_text(frame, work, bytes, method, value, out);
    }
    uint64_t bits = 0;
    {
        fvm_avm2::ByteArrayReadAccess access(bytes);
        if (method.width > access.available())
        {
            return FRE_ILLEGAL_STATE;
        }
        bits = fvm_avm2::read_byte_word(access.data().begin()+bytes.position, method.width, bytes.little);
    }
    if (out)
    {
        FVM_Value result;
        fields::decode_number(method, bits, result);
        const FREResult status = frame.store(result, out);
        if (status != FRE_OK)
        {
            return status;
        }
    }
    bytes.position += method.width;
    return FRE_OK;
}


/* [GC:] EN: Preflight the entire destination, execution work and growth
 * budget before a single transactional resize. String tokens already own
 * valid UTF-8. No throwing operation is needed after a successful resize.
 * RU: Предварительно проверить весь диапазон и бюджеты работы и роста.
 * Токены уже владеют корректным UTF-8. После единственного изменения
 * размера нет операций, способных вызвать исключение. */
FREResult write(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes,
    const fields::Member &method, const FVM_Value &value, FREObject *out)
{
    uint64_t bits = 0;
    const size_t prefix = method.codec == fields::UTF ? FVM_AVM2_UTF_PREFIX_WIDTH : 0;
    size_t width = method.width;
    if (!method.width)
    {
        if (value.type != FVM_VALUE_STRING)
        {
            return FRE_TYPE_MISMATCH;
        }
        width = fvm_value_string_size(&value);
        if (prefix && width > FVM_AVM2_UTF_LENGTH_MAX)
        {
            return FRE_INVALID_ARGUMENT;
        }
        if (fvm_avm2::charge_byte_array(work, width) != FVM_OK)
        {
            return FRE_ILLEGAL_STATE;
        }
    }
    else if (!exact_bits(method, value, bits))
    {
        return FRE_TYPE_MISMATCH;
    }
    const size_t limit = fvm_avm2::byte_array_limit(frame.owner);
    if (width > limit || prefix > limit-width || bytes.position > limit-width-prefix)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    const size_t end = bytes.position+width+prefix;
    const size_t prior = bytes.data.size();
    const size_t growth = end > prior ? end-prior : 0;
    if (growth > frame.available)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    fvm_avm2::ByteArrayWriteAccess access(bytes);
    if (growth)
    {
        const FVM_Result status = access.resize(frame.owner, work, end);
        if (status != FVM_OK)
        {
            return fvm_fre_collections::result(status);
        }
    }
    if (method.width)
    {
        fvm_avm2::write_byte_word(access.data().begin()+bytes.position, width, bytes.little, bits);
    }
    else
    {
        if (prefix)
        {
            fvm_avm2::write_byte_word(access.data().begin()+bytes.position, prefix, bytes.little, width);
        }
        if (width)
        {
            std::memcpy(access.data().begin()+bytes.position+prefix, value.string, width);
        }
    }
    bytes.position = end;
    frame.available -= growth;
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}


/* [GC:] EN: Both operands must be complete, private and unsubscribed.
 * RU: Оба массива должны быть полными, локальными и без подписок. */
bool eligible(ByteArray &bytes)
{
    return !bytes.shared() && bytes.read_end == static_cast<size_t>(-1) && !bytes.domain_subscribed();
}


/* [GC:] EN: Transfer between the receiver and the first argument with
 * optional exact uint32 offset and length in argv. Borrow both facade
 * backings in this owner frame. Debit growth and publish null in out
 * only after checked work, atomic resize and overlap-safe copy.
 * RU: Перенести данные между получателем и первым аргументом. В argv
 * допустимы точные смещение и длина uint32. Удерживать оба буфера в кадре
 * владельца. Списать рост и выдать null в out только после учёта работы,
 * атомарного изменения длины и переноса с учётом перекрытия. */
FREResult transfer_bytes(Frame &frame, FVM_ExecutionWorkScope &work, ByteArray &bytes,
    const FVM_Value &operand, bool read, uint32_t argc, FREObject argv[], FREObject *out)
{
    ByteArray *other = fvm_avm2::byte_array(frame.owner, operand);
    if (!other)
    {
        return FRE_TYPE_MISMATCH;
    }
    if (!eligible(*other))
    {
        return FRE_ILLEGAL_STATE;
    }
    uint32_t values[2] = {0, 0};
    for (uint32_t i = 1; i < argc; ++i)
    {
        const FVM_Value *value = frame.find(argv[i]);
        if (!value)
        {
            return FRE_INVALID_OBJECT;
        }
        if (!fvm_avm2::exact_byte_integer(*value, false, values[i-1]))
        {
            return FRE_TYPE_MISMATCH;
        }
    }
    fvm_avm2::ByteArrayBackingScope receiver(bytes);
    fvm_avm2::ByteArrayBackingScope argument(*other);
    const fvm_avm2::ByteTransfer transfer(bytes, *other, read, values[0], values[1]);
    if (transfer.amount > transfer.available)
    {
        return read ? FRE_ILLEGAL_STATE : FRE_INVALID_ARGUMENT;
    }
    if (!transfer.valid())
    {
        return FRE_INVALID_ARGUMENT;
    }
    const size_t end = transfer.destination+transfer.amount;
    const size_t prior = transfer.target.data.size();
    const size_t growth = (read || transfer.amount) && end > prior ? end-prior : 0;
    if (growth > frame.available || (growth && end > fvm_avm2::byte_array_limit(frame.owner)))
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
    if (fvm_avm2::charge_byte_array(work, transfer.amount) != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (growth)
    {
        fvm_avm2::ByteArrayWriteAccess access(transfer.target);
        const FVM_Result status = access.resize(frame.owner, work, end);
        if (status != FVM_OK)
        {
            return fvm_fre_collections::result(status);
        }
    }
    const FVM_Result status = transfer.commit(frame.owner->runtime, growth != 0);
    if (status != FVM_OK)
    {
        return fvm_fre_collections::result(status);
    }
    frame.available -= growth;
    if (out)
    {
        *out = 0;
    }
    return FRE_OK;
}


/* [GC:] EN: Apply a profile-visible codec key to eligible private bytes
 * in frame. Validate argc/argv without coercion. Publish bytes, cursor,
 * frame debit and optional null out only after successful transformation.
 * RU: Применить доступный профилю кодек key к локальному bytes кадра frame.
 * Проверить argc/argv без преобразования. Заменить буфер, курсор, бюджет
 * и необязательный нулевой out только после успеха. */
FREResult codec(Frame &frame, ByteArray &bytes, const FVM_Value &key, uint32_t argc,
    FREObject argv[], FREObject *out)
{
    using fvm_avm2::core_name;
    const size_t arity = fvm_avm2::byte_array_compression_arity(frame.owner,key);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FRE_NO_SUCH_NAME;
    }
    if (argc > arity)
    {
        return FRE_INVALID_ARGUMENT;
    }
    const bool decode = core_name(key,"uncompress") || core_name(key,"inflate");
    bool raw = core_name(key,"inflate") || core_name(key,"deflate");
    bool lzma = false;
    if (argc)
    {
        const FVM_Value *algorithm = frame.find(argv[0]);
        if (!algorithm)
        {
            return FRE_INVALID_OBJECT;
        }
        if (algorithm->type != FVM_VALUE_STRING)
        {
            return FRE_TYPE_MISMATCH;
        }
        raw = core_name(*algorithm,"deflate");
        lzma = core_name(*algorithm,"lzma");
        if (!raw && !lzma && !core_name(*algorithm,"zlib"))
        {
            return FRE_INVALID_ARGUMENT;
        }
    }
    FVM_ExecutionWorkScope work(frame.owner);
    if (work.step() != FVM_OK)
    {
        return FRE_ILLEGAL_STATE;
    }
    if (!bytes.data.empty())
    {
        size_t limit = fvm_avm2::byte_array_limit(frame.owner);
        if (lzma)
        {
            if (bytes.data.capacity() >= limit)
            {
                return FRE_INSUFFICIENT_MEMORY;
            }
            limit -= bytes.data.capacity();
        }
        limit = std::min(limit,frame.available);
        fvm_avm2::Bytes output;
        const FVM_Result status = lzma ?
            fvm_avm2::transform_lzma(work,bytes.data,output,limit,decode) :
            fvm_avm2::transform_zlib(work,bytes.data,output,limit,decode,raw);
        if (status != FVM_OK)
        {
            return status == FVM_INVALID_ARGUMENT ? FRE_INVALID_ARGUMENT : fvm_fre_collections::result(status);
        }
        frame.available -= output.size();
        bytes.data.swap(output);
        bytes.position = decode ? 0 : bytes.data.size();
    }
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


#include "fre_amf.inc"
#include "fre_color_method.inc"
#include "fre_geometry_methods.inc"
#include "fre_matrix_methods.inc"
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
    const bool color = entry->type == FVM_VALUE_OBJECT && entry->object &&
        entry->object->resource_kind == FVM_RESOURCE_COLOR_TRANSFORM;
    const unsigned fields_count = fvm_fre::geometry_fields(frame->owner,*entry);
    const bool matrix = fvm_fre::matrix_argument(frame->owner,*entry);
    const bool spatial = fvm_fre::spatial_argument(frame->owner,*entry);
    const bool date = fvm_fre::date_argument(frame->owner,*entry);
    if (!spatial && !date && !matrix && !bytes && !color && !fields_count && !fvm_fre::bitmap_argument(frame->owner,*entry))
    {
        return FRE_TYPE_MISMATCH;
    }
    if (bytes && !eligible(*bytes))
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
        if (spatial)
        {
            return fvm_fre::spatial_member(*frame,*entry->object,name,false,argc,argv,out);
        }
        if (date)
        {
            return fvm_fre::date_member(*frame,*entry->object,name,false,argc,argv,out);
        }
        if (matrix)
        {
            return matrix_method(*frame,*entry->object,name,argc,argv,out);
        }
        if (fields_count)
        {
            return geometry_method(*frame,*entry->object,fields_count,name,argc,argv,out);
        }
        if (color)
        {
            return fvm_fre::color_argument(frame->owner, *entry) ?
                color_method(*frame,*entry->object,name,argc,argv,out) : FRE_TYPE_MISMATCH;
        }
        if (!bytes)
        {
            return fvm_fre::bitmap_method(*frame,*entry,name,argc,argv,out);
        }
        FVM_Value key;
        fvm_value_string(&key,name);
        if (!direct_method(*entry->object,name))
        {
            return FRE_NO_SUCH_NAME;
        }
        if (!std::strcmp(name, "readObject") || !std::strcmp(name, "writeObject"))
        {
            return amf_method(*frame, *bytes, !std::strcmp(name, "readObject"), argc, argv, out);
        }
        if (fvm_avm2::byte_array_compression_member(key))
        {
            return codec(*frame,*bytes,key,argc,argv,out);
        }
        const fields::Member *method = fields::field(key);
        if (!method)
        {
            return FRE_NO_SUCH_NAME;
        }
        const bool copy = method->codec == fields::Copy;
        if (argc > method->arity || argc < (copy ? 1U : method->arity))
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
        if (method->codec == fields::Text)
        {
            return decode_field(*frame,work,*bytes,0,0,out);
        }
        if (method->codec == fields::MultiByte)
        {
            return multibyte(*frame,work,*bytes,method->input,*value,argv[1],out);
        }
        if (copy)
        {
            return transfer_bytes(*frame, work, *bytes, *value, method->input, argc, argv, out);
        }
        return method->input ? read(*frame,work,*bytes,*method,value,out) :
            write(*frame,work,*bytes,*method,*value,out);
    }
    catch (const std::bad_alloc &)
    {
        return FRE_INSUFFICIENT_MEMORY;
    }
}
