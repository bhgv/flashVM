/* [GC:] FlashVM: exact accounting for context-owned counted string buffers without collection. */
#include "runtime.hpp"
#include "flashvm/gc.h"
#include "string_internal.hpp"
#include "source_origin.hpp"
#include <cstring>
#include <new>
#include <climits>

#define FVM_LITERAL_STRING_CACHE_MAX_BYTES 128U /* Cache repeated names and other short operands. */


/* [GC:] Sum physical payload/terminator bytes without reading text or changing arena ownership. */
extern "C" FVM_Result fvm_gc_string_stats(FVM_Context *c, FVM_GCStringStats *out)
{ /* [GC:] Reject invalid or tearing-down contexts before observing their allocation vector. */
    if (!c || !out || c->destroying)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Build an unpublished snapshot so overflow never modifies caller output. */
    FVM_GCStringStats result = {0, 0, 0};
    /* [GC:] Count only registered allocations, not unused descriptor vector capacity. */
    result.buffers = c->strings.size();
    /* [GC:] Traverse immutable descriptors on the owning VM thread without invoking callbacks. */
    for (size_t i = 0; i < c->strings.size(); ++i)
    { /* [GC:] Use stored byte counts rather than strlen, which loses embedded NUL payloads. */
        const FVM_ContextString &entry = c->strings[i];
        /* [GC:] Null active descriptors violate the ownership invariant. */
        if (!entry.data)
        {
            return FVM_ERROR;
        }
        /* [GC:] Check each addition before computing allocation length or accumulated totals. */
        if (entry.length == (size_t)-1 || entry.length > (size_t)-1 - result.payload_bytes ||
            entry.length + 1 > (size_t)-1 - result.allocated_bytes)
        {
            return FVM_UNSUPPORTED;
        }
        /* [GC:] Account exact copied payload bytes, including UTF-16 surrogate encodings. */
        result.payload_bytes += entry.length;
        /* [GC:] Each tracked allocation reserves its counted payload and one final NUL. */
        result.allocated_bytes += entry.length + 1;
    }
    /* [GC:] Publish the complete scalar snapshot only after all descriptors are validated. */
    *out = result;
    return FVM_OK;
}

/* [GC:] Pointer-sized integer keys must represent every supported flat-address target pointer. */
typedef char FVM_StringPointerWidth[sizeof(size_t) >= sizeof(void *) ? 1 : -1];


/* [GC:] EN/RU: See reference_pages.hpp / См. reference_pages.hpp. */
const char *fvm_gc_owned_text(FVM_Context *context, const FVM_Value &value)
{
    return context && value.type == FVM_VALUE_STRING && value.string ?
        context->string_allocations.owner(value.string) : 0;
}


/* [GC:] EN/RU: See reference_pages.hpp / См. reference_pages.hpp. */
bool fvm_gc_traces_text(const FVM_Context *context)
{
    return context && context->gc_strings_traced;
}


/* [GC:] Register both ownership indexes atomically; buffer cleanup stays with caller on failure. */
void fvm_context_adopt_string(FVM_Context *c, char *data, size_t length)
{ /* [GC:] Index exact allocation starts without reading external or resource-owned memory. */
    c->gc_background.frame = 0;
    size_t address = reinterpret_cast<size_t>(data);
    /* [GC:] Publish the future descriptor index before vector growth can fail. */
    size_t &slot = c->string_allocations.insert(address, length, c->strings.size());
    /* [GC:] Roll back the ownership map if descriptor allocation fails. */
    try
    { /* [GC:] One descriptor records ownership and counted payload length together. */
        c->strings.push_back(FVM_ContextString(data, length, &slot));
        c->string_pages.append(data, length);
        /* [GC:] String-only workloads contribute to automatic scheduling in traced mode. */
        if (c->gc_strings_traced && c->gc_allocations < ULONG_MAX)
        { /* [GC:] Charge this successful traced-string allocation without counter overflow. */
            ++c->gc_allocations;
        }
    }
    catch (...)
    { /* [GC:] No descriptor owns the buffer when insertion did not finish. */
        c->string_allocations.erase(address);
        throw;
    }
}


/* [GC:] EN/RU: See runtime.hpp. / См. runtime.hpp. */
FVM_StringIndexEntry *fvm_context_detach_string(FVM_Context *c, const char *data, bool read_cache_cleared)
{
    if (!read_cache_cleared)
    {
        c->string_reads.forget(data);
    }
    const size_t address = reinterpret_cast<size_t>(data);
    FVM_StringIndexEntry *entry = c->string_allocations.extract(address);
    if (!c->crash.blocks.empty())
    {
        fvm_debug_forget_block(c, address);
    }
    return entry;
}


/* [GC:] EN/RU: See runtime.hpp. / См. runtime.hpp. */
void fvm_context_forget_string(FVM_Context *context, const char *data)
{
    delete fvm_context_detach_string(context, data, false);
}

/* [GC:] EN/RU: See string_storage.hpp. / См. string_storage.hpp. */
FVM_Result fvm_context_string_length(FVM_Context *context, const FVM_Value &text, size_t bytes, size_t &units)
{
    const FVM_StringOwnership::iterator owned =
        context->string_allocations.find(reinterpret_cast<size_t>(text.string));
    if (owned != context->string_allocations.end() && owned->second.index < context->strings.size())
    {
        FVM_ContextString &storage = context->strings[owned->second.index];
        if (storage.length == bytes)
        {
            if (storage.units == static_cast<size_t>(-1))
            {
                const FVM_Result status = fvm_string_unit_count(text.string, bytes, units);
                if (status != FVM_OK)
                {
                    return status;
                }
                storage.units = units;
            }
            units = storage.units;
            return FVM_OK;
        }
    }
    return fvm_string_unit_count(text.string, bytes, units);
}


/* [GC:] EN/RU: See string_storage.hpp. / См. string_storage.hpp. */
FVM_Result fvm_string_read_view(FVM_Context *context, const FVM_Value &text,
                               const fvm_detail::vector<unsigned int> *&units)
{
    if (text.type != FVM_VALUE_STRING || !text.string)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t bytes = fvm_string_size(text);
    if (bytes < FVM_STRING_READ_MIN_BYTES || bytes > FVM_STRING_READ_MAX_BYTES)
    {
        return FVM_NOT_FOUND;
    }
    FVM_StringReadCache &cache = context->string_reads;
    for (unsigned i = 0; i < FVM_STRING_READ_SLOTS; ++i)
    {
        const FVM_StringReadView &view = cache.views[i];
        if (view.source == text.string && view.bytes == bytes)
        {
            units = &view.units;
            return FVM_OK;
        }
    }
    const FVM_StringOwnership::iterator owned =
        context->string_allocations.find(reinterpret_cast<size_t>(text.string));
    if (owned == context->string_allocations.end() || owned->second.index >= context->strings.size() ||
        context->strings[owned->second.index].length != bytes)
    {
        return FVM_NOT_FOUND;
    }
    FVM_StringReadView &view = cache.views[cache.next];
    view.source = 0;
    view.units.clear();
    const FVM_Result result = fvm_string_units(text, view.units);
    if (result == FVM_OK)
    {
        view.source = text.string;
        view.bytes = bytes;
        units = &view.units;
        cache.next = (cache.next + 1) % FVM_STRING_READ_SLOTS;
    }
    return result;
}


/* [GC:] Snapshot successful native string views while their receiver/capture roots remain active.
 */
FVM_Result fvm_native_result(FVM_Context *c, FVM_Result status, FVM_Value *value)
{ /* [GC:] Failed callbacks retain their existing status and do not publish successful results. */
    if (status != FVM_OK || !value)
    {
        return status;
    }
    /* [GC:] Validate the returned string and any primitive metatable before retaining it. */
    FVM_Result result = fvm_validate_value(c, value);
    if (result != FVM_OK)
    {
        return result;
    }
    /* [GC:] Validate object ownership, primitive metadata and enum representation before type
     * access. */
    if (value->type != FVM_VALUE_STRING)
    {
        return FVM_OK;
    }
    /* [GC:] Keep counted NUL/surrogate bytes intact; legacy terminated results resolve their count.
     */
    size_t length = fvm_string_size(*value);
    /* [GC:] Reuse known context storage rather than duplicating each getter/function result. */
    FVM_StringOwnership::iterator owned =
        c->string_allocations.find(reinterpret_cast<size_t>(value->string));
    if (owned != c->string_allocations.end())
    { /* [GC:] Reject a native view extending beyond its registered owned buffer. */
        return owned->second.index < c->strings.size() && c->strings[owned->second.index].data == value->string &&
                       length <= c->strings[owned->second.index].length
                   ? FVM_OK
                   : FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Check terminator growth before allocating a snapshot of foreign/resource-owned data. */
    if (length == (size_t)-1)
    {
        return FVM_OUT_OF_MEMORY;
    }
    /* [GC:] The local buffer remains unpublished until both ownership indexes accept it. */
    char *copy = new (std::nothrow) char[length + 1];
    if (!copy)
    {
        return FVM_OUT_OF_MEMORY;
    }
    /* [GC:] Copy while the native call barrier still retains the original resource owner. */
    std::memcpy(copy, value->string, length);
    /* [GC:] Preserve C terminated access without discarding counted embedded NUL bytes. */
    copy[length] = 0;
    /* [GC:] Ensure allocation failure cannot leave a dangling index or an unowned snapshot. */
    try
    { /* [GC:] Transfer the completed snapshot to the context. */
        fvm_context_adopt_string(c, copy, length);
    }
    catch (...)
    { /* [GC:] The caller still owns the unpublished buffer after failed adoption. */
        delete[] copy;
        return FVM_OUT_OF_MEMORY;
    }
    /* [GC:] Replace only string storage fields; preserve primitive metatable and other value state.
     */
    value->string = copy;
    /* [GC:] Retain the exact byte count independently of the native owner's lifetime. */
    value->string_size = length;
    return FVM_OK;
}


/* [GC:] EN: Intern length prepared bytes from text in context and return the
 * owned value in out. Allocation failure leaves the weak cache unpublished.
 * RU: Сохранить length подготовленных байтов text в context и вернуть значение
 * в out. При отказе выделения памяти запись кэша не меняется. */
static FVM_Result intern_literal(FVM_Context *context, const char *text, size_t length, FVM_Value *out)
{
    size_t *address = 0;
    if (length <= FVM_LITERAL_STRING_CACHE_MAX_BYTES)
    {
        size_t hash = length;
        for (size_t i = 0; i < length; ++i)
        {
            hash = hash * 33U ^ static_cast<unsigned char>(text[i]);
        }
        address = &context->literal_strings.addresses[hash % FVM_LITERAL_STRING_SLOTS];
        if (*address)
        {
            /* [GC:] Find the live descriptor first. A collected or reallocated
             * address is safe to reuse only when its current bytes match.
             * RU: Сначала найти живую запись. При повторном использовании
             * адреса проверить новые байты перед выдачей строки. */
            const FVM_StringOwnership::iterator live = context->string_allocations.find(*address);
            if (live != context->string_allocations.end() && live->second.index < context->strings.size())
            {
                const FVM_ContextString &entry = context->strings[live->second.index];
                if (reinterpret_cast<size_t>(entry.data) == *address && entry.length == length &&
                    !std::memcmp(entry.data, text, length))
                {
                    return fvm_value_string_bytes(out, entry.data, length);
                }
            }
        }
    }

    FVM_Result status = fvm_value_string_bytes(out, text, length);
    if (status == FVM_OK)
    {
        status = fvm_native_result(context, FVM_OK, out);
    }
    if (status == FVM_OK && address)
    {
        *address = reinterpret_cast<size_t>(out->string);
    }
    return status;
}


/* [GC:] EN: Widen length legacy AVM1 operand bytes to matching Unicode
 * units, then intern in context. Set out only on success.
 * RU: Преобразовать length байт старого операнда AVM1 в соответствующие
 * единицы Unicode, затем сохранить строку в context. Записать out при успехе. */
static FVM_Result import_legacy_literal(FVM_Context *context, const char *text, size_t length, FVM_Value *out)
{
    size_t first = 0;
    while (first < length && static_cast<unsigned char>(text[first]) < FVM_UTF8_ASCII_LIMIT)
    {
        ++first;
    }
    if (first == length)
    {
        return intern_literal(context, text, length, out);
    }

    try
    {
        fvm_detail::vector<char> decoded;
        decoded.reserve(length);
        for (size_t offset = 0; offset < first; ++offset)
        {
            decoded.push_back(text[offset]);
        }
        for (size_t offset = first; offset < length; ++offset)
        {
            const unsigned int unit = static_cast<unsigned char>(text[offset]);
            FVM_Result status = fvm_string_append(unit, decoded);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        return intern_literal(context, decoded.begin(), decoded.size(), out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: Read one literal unit, or return false when the advertised bytes are incomplete.
 * RU: Прочитать единицу литерала или вернуть false при неполной последовательности. */
static bool read_flash_literal_unit(const char *text, size_t length, size_t &offset, unsigned long &unit)
{
    const unsigned int lead = static_cast<unsigned char>(text[offset]);
    if (lead <= FVM_UTF8_CONTINUATION_BYTE_MAX)
    {
        ++offset;
        unit = lead;
        return true;
    }

    /* EN: Flash counts the leading one bits, up to six sequence bytes.
     * RU: Flash считает начальные единичные биты, до шести байт на последовательность. */
    const unsigned int max_width = 6;
    unsigned int mask = FVM_UTF8_ASCII_LIMIT;
    unsigned int width = 0;
    while ((lead & mask) && width < max_width)
    {
        ++width;
        mask >>= 1;
    }
    if (width > length - offset)
    {
        offset = length;
        return false;
    }

    const size_t first = offset;
    offset += width;
    if (width >= FVM_UTF8_MAX_SEQUENCE_BYTES)
    {
        unit = FVM_UNICODE_REPLACEMENT_CHARACTER;
        return true;
    }
    unit = lead & (mask - 1);
    for (size_t cursor = first + 1; cursor < offset; ++cursor)
    {
        const unsigned int byte = static_cast<unsigned char>(text[cursor]);
        if ((byte & FVM_UTF8_CONTINUATION_CLASS_MASK) != FVM_UTF8_CONTINUATION_MARKER)
        {
            unit = FVM_UNICODE_REPLACEMENT_CHARACTER;
            return true;
        }
        unit = (unit << FVM_UTF8_CONTINUATION_PAYLOAD_BITS) | (byte & FVM_UTF8_CONTINUATION_PAYLOAD_MASK);
    }
    return true;
}


/* [GC:] EN: See literal_strings.hpp. / RU: См. literal_strings.hpp. */
FVM_Result fvm_literal_string(FVM_Context *context, const char *text, size_t length, FVM_Value *out, bool direct_push)
{
    if (!context->swf_loaded)
    {
        return intern_literal(context, text, length, out);
    }
    if (context->swf_info.version < FVM_SWF_VERSION_6)
    {
        return import_legacy_literal(context, text, length, out);
    }

    const bool retain_zero = direct_push && context->swf_info.version >= FVM_SWF_VERSION_8;
    size_t first = 0;
    while (first < length)
    {
        size_t next = first + 1;
        if (static_cast<unsigned char>(text[first]) >= FVM_UTF8_ASCII_LIMIT)
        {
            unsigned long unit = 0;
            next = first;
            if (fvm_string_read(text, length, next, unit) != FVM_OK || unit >= FVM_UTF16_SUPPLEMENTARY_OFFSET)
            {
                break;
            }
        }
        first = next;
    }
    if (first == length)
    {
        return intern_literal(context, text, length, out);
    }

    try
    {
        fvm_detail::vector<char> decoded;
        decoded.reserve(length);
        for (size_t offset = 0; offset < first; ++offset)
        {
            decoded.push_back(text[offset]);
        }
        size_t offset = first;
        while (offset < length)
        {
            unsigned long unit = 0;
            if (!read_flash_literal_unit(text, length, offset, unit) || (!unit && (!retain_zero || offset == length)))
            {
                break;
            }
            const FVM_Result status = fvm_string_append(unit, decoded);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        return intern_literal(context, decoded.size() ? decoded.begin() : text, decoded.size(), out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
