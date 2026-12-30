/* Copyright (c) 2026 bhgv
 * [GC:] EN: Bind compiled PCRE2 patterns to AS3 objects and exercise their cursor.
 * RU: Закреплять шаблоны PCRE2 за объектами AS3 и обновлять их курсор.
 */
#include "activation.hpp"
#include "abc_ids.h"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "instance.hpp"
#include "loader_state.hpp"
#include "regexp.hpp"
#include "regexp_snapshot.hpp"
#include "byte_array.hpp"
#include "../core/string_internal.hpp"
#include "../core/numeric_words.hpp"
#include "flashvm/swf.h"
#include "../core/object_root_scope.hpp"
#include "../gc/common/leaf_release.hpp"
#include "../standard/base_state.hpp"
#include "../standard/movieclip_storage.hpp"
#include <memory>

#define FVM_REGEXP_SOURCE_SLOT 0UL /* Private traced slot for the original counted pattern. */
#define FVM_REGEXP_FLAGS_ARGUMENT_ERROR 1100 /* A RegExp input together with a flags argument. */
#define FVM_REGEXP_PATTERN_MAX_UNITS 65535U /* Limit compile-time work and native memory per expression. */

namespace fvm_avm2
{
namespace
{


/* EN: Own the mapping between AS3 option names, letters and native bits.
 * RU: Хранить соответствие имён и букв флагов AS3 нативным битам. */
struct Flag
{
    const char *name; /* Public Boolean property. */
    unsigned int letter; /* Character used in a flag string. */
    uint32_t bit; /* PCRE2 bit, or zero for AS3-only g. */
};

const size_t CursorBytes = 4U;        /* Big-endian Int32 bit pattern of lastIndex. */
const size_t SnapshotBytes = 5U;      /* Cursor followed by the AS3 option bitset. */
const unsigned SnapshotFlags = 31U; /* Bits in the canonical AS3 flag order below. */

const Flag Flags[] = {{"global", 'g', 0}, {"ignoreCase", 'i', PCRE2_CASELESS},
    {"multiline", 'm', PCRE2_MULTILINE}, {"dotall", 's', PCRE2_DOTALL},
    {"extended", 'x', PCRE2_EXTENDED}}; /* Canonical toString order. */


/* EN: Release resource through the native object finalizer.
 * RU: Освободить resource через финализатор объекта. */
void release_pattern(void *resource)
{
    delete static_cast<RegexPattern *>(resource);
}


/* EN: Compile owned UTF-16 units into pattern and return the native status.
 * RU: Скомпилировать единицы UTF-16 в pattern и вернуть состояние компилятора. */
FVM_Result compile_units(RegexPattern &pattern, const Units &units)
{
    pattern.source.reserve(units.size() + 1);
    for (size_t i = 0; i < units.size(); ++i)
    {
        pattern.source.push_back(static_cast<PCRE2_UCHAR>(units[i]));
    }
    pattern.source.push_back(0);
    int error;
    pattern.code = pattern.compile(false, error);
    return pattern.code ? FVM_OK : (error == PCRE2_ERROR_HEAP_FAILED ? FVM_OUT_OF_MEMORY : FVM_INVALID_ARGUMENT);
}
}


/* EN/RU: See regexp_snapshot.hpp. / См. regexp_snapshot.hpp. */
FVM_Result capture_regexp(const FVM_Object &object, fvm_detail::string &output)
{
    const RegexPattern *pattern = static_cast<const RegexPattern *>(object.resource);
    if (!pattern || !object.resource_result_valid || object.resource_result.type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double index = object.resource_result.number;
    if (!(index >= FVM_INT32_MIN_NUMBER && index <= FVM_INT32_MAX_NUMBER) ||
        index != static_cast<int32_t>(index))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char data[SnapshotBytes] = {0};
    write_byte_word(data, CursorBytes, false, static_cast<uint32_t>(static_cast<int32_t>(index)));
    for (size_t i = 0; i < sizeof(Flags) / sizeof(*Flags); ++i)
    {
        if (Flags[i].bit ? (pattern->options & Flags[i].bit) != 0 : pattern->global)
        {
            data[CursorBytes] |= static_cast<unsigned char>(1U << i);
        }
    }
    fvm_detail::string encoded(reinterpret_cast<const char *>(data), SnapshotBytes);
    output.swap(encoded);
    return FVM_OK;
}


/* EN/RU: See regexp_snapshot.hpp. / См. regexp_snapshot.hpp. */
bool regexp_snapshot_valid(const fvm_detail::string &input)
{
    return input.size() == SnapshotBytes &&
        (static_cast<unsigned char>(input[CursorBytes]) & ~SnapshotFlags) == 0;
}


/* [GC:] EN/RU: See regexp_snapshot.hpp. / См. regexp_snapshot.hpp. */
FVM_Result restore_regexp(FVM_Object &object, const fvm_detail::string &input)
{
    const FVM_Value source = load_slot(&object, FVM_REGEXP_SOURCE_SLOT);
    if (!regexp_snapshot_valid(input) || source.type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t limit = object.owner->runtime->config.memory_limit_bytes ?
        object.owner->runtime->config.memory_limit_bytes : FVM_SWF_DEFAULT_LIMIT;
    if (fvm_string_size(source) > FVM_REGEXP_PATTERN_MAX_UNITS ||
        fvm_string_size(source) > limit / (sizeof(unsigned int) + sizeof(PCRE2_UCHAR)))
    {
        return FVM_OUT_OF_MEMORY;
    }
    Units units;
    FVM_Result status = fvm_string_units(source, units);
    if (status != FVM_OK)
    {
        return status;
    }
    std::auto_ptr<RegexPattern> pattern(new RegexPattern);
    const unsigned char *data = reinterpret_cast<const unsigned char *>(input.data());
    for (size_t i = 0; i < sizeof(Flags) / sizeof(*Flags); ++i)
    {
        if (data[CursorBytes] & (1U << i))
        {
            pattern->options |= Flags[i].bit;
            pattern->global = pattern->global || !Flags[i].bit;
        }
    }
    status = compile_units(*pattern, units);
    if (status == FVM_OK)
    {
        const unsigned long word = read_byte_word(data, CursorBytes, false);
        fvm_value_number(&object.resource_result, fvm_numeric_signed_word(word));
        object.resource_result_valid = true;
        object.resource = pattern.release();
        object.release_resource = release_pattern;
    }
    return status;
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
RegexPattern *regex_pattern(FVM_Context *context, const FVM_Value &value)
{
    return value.type == FVM_VALUE_OBJECT && value.object && value.object->owner == context &&
        value.object->resource_kind == FVM_RESOURCE_AVM2_REGEXP ?
        static_cast<RegexPattern *>(value.object->resource) : 0;
}


/* [GC:] EN/RU: See leaf_release.hpp. / См. leaf_release.hpp. */
bool regex_leaf_release(const FVM_Object &object)
{
    return object.release_resource == release_pattern;
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
FVM_Result read_regexp(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &key, FVM_Value &out)
{
    const RegexPattern *pattern = regex_pattern(context, receiver);
    if (!pattern)
    {
        return FVM_NOT_FOUND;
    }
    if (core_name(key, "lastIndex"))
    {
        out = receiver.object->resource_result;
        return FVM_OK;
    }
    if (core_name(key, "source"))
    {
        out = load_slot(receiver.object, FVM_REGEXP_SOURCE_SLOT);
        return FVM_OK;
    }
    for (size_t i = 0; i < sizeof(Flags) / sizeof(*Flags); ++i)
    {
        if (core_name(key, Flags[i].name))
        {
            fvm_value_boolean(&out, Flags[i].bit ? (pattern->options & Flags[i].bit) != 0 : pattern->global);
            return FVM_OK;
        }
    }
    return FVM_NOT_FOUND;
}


/* EN: Return the declared argument count of a RegExp method.
 * RU: Вернуть объявленное число параметров метода RegExp. */
size_t regexp_arity(const FVM_Value &key)
{
    if (core_name(key, "exec") || core_name(key, "test"))
    {
        return 1;
    }
    return core_name(key, "toString") ? 0 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Render /source/flags using the rooted receiver and context-owned output.
 * RU: Собрать /source/flags с удерживаемым receiver и результатом в памяти контекста. */
FVM_Result format_regexp(Script &script, const FVM_Value &receiver, FVM_Value &out)
{
    const RegexPattern *pattern = regex_pattern(script.context, receiver);
    Units units;
    units.push_back('/');
    const FVM_Value source = load_slot(receiver.object, FVM_REGEXP_SOURCE_SLOT);
    const FVM_Result status = decode_text(script, source, FVM_REGEXP_PATTERN_MAX_UNITS * 3, units);
    if (status != FVM_OK)
    {
        return status;
    }
    units.push_back('/');
    for (size_t i = 0; i < sizeof(Flags) / sizeof(*Flags); ++i)
    {
        if (Flags[i].bit ? (pattern->options & Flags[i].bit) != 0 : pattern->global)
        {
            units.push_back(Flags[i].letter);
        }
    }
    return encode_text(script, units, 0, units.size(), out);
}


/* EN: Borrow frame for all calls on this operation.
 * RU: Заимствовать frame на время вызовов операции. */
RegexOperation::RegexOperation(Activation &frame) : frame_(frame)
{
}


/* [GC:] EN: Compile checked UTF-16 source and flags with the calling work allowance.
 * RU: Скомпилировать source и flags в UTF-16 с учётом бюджета вызова. */
FVM_Result RegexOperation::compile(RegexPattern &pattern, const FVM_Value &source, const FVM_Value &flags)
{
    Units units;
    Script &script = frame_.script_;
    const size_t limit = frame_.available_ / (sizeof(unsigned int) + sizeof(PCRE2_UCHAR));
    FVM_Result status = decode_text(script, flags, limit, units);
    if (status != FVM_OK)
    {
        return status;
    }
    for (size_t i = 0; i < units.size(); ++i)
    {
        for (size_t j = 0; j < sizeof(Flags) / sizeof(*Flags); ++j)
        {
            if (units[i] == Flags[j].letter)
            {
                pattern.options |= Flags[j].bit;
                pattern.global = pattern.global || !Flags[j].bit;
                break;
            }
        }
    }
    units.clear();
    status = decode_text(script, source, limit < FVM_REGEXP_PATTERN_MAX_UNITS ? limit : FVM_REGEXP_PATTERN_MAX_UNITS, units);
    if (status != FVM_OK)
    {
        return status;
    }
    status = compile_units(pattern, units);
    return status == FVM_INVALID_ARGUMENT ?
        raise_error(script.context, NativeSyntaxError, "Invalid RegExp pattern", 0) : status;
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
FVM_Result RegexOperation::construct(bool convert, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (count > 2)
    {
        return raise_error(context, NativeArgumentError, "RegExp expects up to two arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    const RegexPattern *original = count ? regex_pattern(context, args[0]) : 0;
    const bool flags_given = count > 1 && args[1].type != FVM_VALUE_UNDEFINED;
    if (original && flags_given)
    {
        return raise_error(context, NativeTypeError, "Cannot change flags on a RegExp argument", FVM_REGEXP_FLAGS_ARGUMENT_ERROR);
    }
    if (original && convert)
    {
        out = args[0];
        return FVM_OK;
    }
    fvm_detail::vector<FVM_Value> values(2);
    FVM_ValueVectorRootScope roots(context, values);
    fvm_value_string(&values[0], "");
    fvm_value_string(&values[1], "");
    std::auto_ptr<RegexPattern> pattern(new RegexPattern);
    if (original)
    {
        values[0] = load_slot(args[0].object, FVM_REGEXP_SOURCE_SLOT);
        pattern->options = original->options;
        pattern->global = original->global;
        pattern->source = original->source;
        pattern->code = pcre2_code_copy(original->code);
        if (!pattern->code)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    else
    {
        FVM_Result status = FVM_OK;
        if (count && args[0].type != FVM_VALUE_UNDEFINED)
        {
            values[0] = args[0];
            status = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS, true);
        }
        if (status == FVM_OK && flags_given)
        {
            values[1] = args[1];
            status = frame_.coerce_operand(values[1], StringType, FVM_AVM2_NO_CLASS, true);
        }
        if (status == FVM_OK)
        {
            status = compile(*pattern, values[0], values[1]);
        }
        if (status != FVM_OK)
        {
            return status;
        }
    }
    FVM_Object *object = 0;
    const FVM_Result status = fvm_object_create(context, &object);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, object);
    object->resource_kind = FVM_RESOURCE_AVM2_REGEXP;
    object->resource = pattern.release();
    object->release_resource = release_pattern;
    object->resource_result_valid = true;
    fvm_value_number(&object->resource_result, 0);
    object->indexed[FVM_REGEXP_SOURCE_SLOT] = values[0];
    out = fvm_movieclip_storage::object(object);
    return FVM_OK;
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
FVM_Result RegexOperation::write(const FVM_Value &receiver, const FVM_Value &key, const FVM_Value &assigned)
{
    if (core_name(key, "lastIndex"))
    {
        FVM_Value index = assigned;
        const FVM_Result status = frame_.coerce_operand(index, IntType, FVM_AVM2_NO_CLASS);
        if (status == FVM_OK)
        {
            receiver.object->resource_result = index;
        }
        return status;
    }
    FVM_Value ignored;
    const bool known = read_regexp(frame_.script_.context, receiver, key, ignored) == FVM_OK ||
        regexp_arity(key) != FVM_AVM2_NO_METHOD;
    return raise_error(frame_.script_.context, NativeReferenceError, "Cannot assign RegExp property",
        known ? FVM_AVM2_READ_ONLY_ERROR : FVM_AVM2_SEALED_WRITE_ERROR);
}


/* EN/RU: See regexp.hpp. / См. regexp.hpp. */
FVM_Result RegexOperation::method(const FVM_Value &receiver, const FVM_Value &key,
                                   size_t count, const FVM_Value *args, FVM_Value &out)
{
    const size_t arity = regexp_arity(key);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    Script &script = frame_.script_;
    if (count > arity)
    {
        return raise_error(script.context, NativeArgumentError, "Wrong number of RegExp arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (arity == 0)
    {
        return format_regexp(script, receiver, out);
    }
    fvm_detail::vector<FVM_Value> roots(1);
    FVM_ValueVectorRootScope retained(script.context, roots);
    fvm_value_string(&roots[0], "");
    if (count)
    {
        roots[0] = args[0];
        const FVM_Result status = frame_.coerce_operand(roots[0], StringType, FVM_AVM2_NO_CLASS, true);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    Units units;
    FVM_Result status = decode_text(script, roots[0], frame_.available_ / sizeof(unsigned int), units);
    if (status != FVM_OK)
    {
        return status;
    }
    const RegexPattern &pattern = *regex_pattern(script.context, receiver);
    RegexMatcher match(pattern, script.work);
    status = match.prepare(units, frame_.available_ - units.size() * sizeof(unsigned int));
    if (status != FVM_OK)
    {
        return status;
    }
    const double position = pattern.global ? receiver.object->resource_result.number : 0;
    bool found = false;
    if (position >= 0 && position <= static_cast<double>(units.size()))
    {
        status = match.next(static_cast<size_t>(position), found);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (pattern.global)
    {
        size_t begin = 0, end = 0;
        if (found && !match.span(0, begin, end))
        {
            return FVM_ERROR;
        }
        fvm_value_number(&receiver.object->resource_result, end);
    }
    if (core_name(key, "test"))
    {
        fvm_value_boolean(&out, found);
        return FVM_OK;
    }
    if (!found)
    {
        default_value(ObjectType, out);
        return FVM_OK;
    }
    return exec_result(match, units, roots[0], pattern, out);
}
}
