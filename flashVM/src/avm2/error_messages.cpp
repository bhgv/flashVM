/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve Error messages and construct the thrown value in the caller's activation.
 * RU: Получить сообщения Error и создать выбрасываемое значение в активации вызывающего.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "native_library.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "flashvm/exception.h"
#include "flashvm/standard.h"
#include <cstdio>
#include <cstring>

#define FVM_AVM2_ERROR_FORMAT_PARAMETERS 6 /* Placeholders %1 through %6 accept a value. */
#define FVM_AVM2_ERROR_NOT_A_CONSTRUCTOR 1007 /* Error.throwError received a null class. */

namespace fvm_avm2
{
namespace
{


/* EN: Pair one core diagnostic id with the text following its English header.
 * RU: Сопоставить номер диагностики с текстом после английского заголовка. */
struct Message
{
    int id;           /* Stable Player error number. */
    const char *text; /* Counted by its terminating NUL. */
};

const Message CoreMessages[] = {
#include "../../external/avmplus_errors/messages.inc"
};


/* EN: Find an exact core template or return null for an unlisted id.
 * RU: Найти соответствующий шаблон ядра или вернуть null для отсутствующего номера. */
const char *message_text(int id)
{
    size_t first = 0, last = sizeof(CoreMessages) / sizeof(*CoreMessages);
    while (first < last)
    {
        const size_t mid = first + (last - first) / 2;
        if (CoreMessages[mid].id < id)
        {
            first = mid + 1;
        }
        else if (CoreMessages[mid].id > id)
        {
            last = mid;
        }
        else
        {
            return CoreMessages[mid].text;
        }
    }
    return 0;
}
}


/* [GC:] EN/RU: See native_library.hpp. / См. native_library.hpp. */
FVM_Result LibraryOperation::error_method(bool throws, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const size_t required = throws ? 2 : 1;
    if (count < required || (!throws && count != required))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Error arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(4);
    FVM_ValueVectorRootScope roots(context, values);
    FVM_Value &klass = values[0], &message = values[1], &index = values[2], &substitution = values[3];
    if (throws)
    {
        klass = args[0];
        const FVM_Result result = frame_.coerce_operand(klass, ClassType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    index = args[required - 1];
    const FVM_Result coerced = frame_.coerce_operand(index, throws ? UIntType : IntType, FVM_AVM2_NO_CLASS);
    if (coerced != FVM_OK)
    {
        return coerced;
    }
    FVM_Value signed_id = index;
    const FVM_Result converted = coerce(context, signed_id, IntType);
    if (converted != FVM_OK)
    {
        return converted;
    }
    const int id = static_cast<int>(signed_id.number);
    char header[32];
    std::snprintf(header, sizeof(header), "Error #%d", id);
    fvm_detail::vector<char> text;
    text.assign(header, header + std::strlen(header));
    const char *body = message_text(id);
    if (body && *body)
    {
        text.push_back(':');
        text.push_back(' ');
        for (; *body; ++body)
        {
            if (!throws || *body != '%' || body[1] < '0' || body[1] > '9')
            {
                text.push_back(*body);
                continue;
            }
            const size_t slot = *++body - '0';
            if (!slot || slot > FVM_AVM2_ERROR_FORMAT_PARAMETERS || slot > count - required)
            {
                continue;
            }
            substitution = args[required + slot - 1];
            const FVM_Result result = frame_.coerce_operand(substitution, StringType, FVM_AVM2_NO_CLASS, true);
            if (result != FVM_OK)
            {
                return result;
            }
            const size_t bytes = fvm_value_string_size(&substitution);
            if (text.size() > frame_.available_ || bytes > frame_.available_ - text.size())
            {
                return FVM_OUT_OF_MEMORY;
            }
            if (bytes)
            {
                const size_t offset = text.size();
                text.resize(offset + bytes);
                std::memcpy(text.begin() + offset, substitution.string, bytes);
            }
        }
    }
    FVM_Value temporary;
    fvm_value_string_bytes(&temporary, text.begin(), text.size());
    const FVM_Result stored = fvm_value_to_string(context, &temporary, &message);
    if (stored != FVM_OK)
    {
        return stored;
    }
    if (!throws)
    {
        out = message;
        return FVM_OK;
    }
    if (klass.type == FVM_VALUE_NULL)
    {
        return raise_error(context, NativeTypeError, "Instantiation attempted on a non-constructor.",
                           FVM_AVM2_ERROR_NOT_A_CONSTRUCTOR);
    }
    const FVM_Result created = frame_.construct(klass, 2, &message, out);
    return created == FVM_OK ? fvm_exception_raise(context, &out) : created;
}
}
