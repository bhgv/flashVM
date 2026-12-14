/* Copyright (c) 2026 bhgv
 * [GC:] EN: Expose counted legacy XML tokens and parse statuses through XMLTag.
 * RU: Предоставить токены старого XML и статусы разбора через XMLTag.
 */
#include "core_members.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include "library_values.hpp"
#include "slot_records.hpp"
#include "../standard/xml/xml_internal.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Borrow the parser input and advance a bounded byte cursor.
 * RU: Заимствовать вход парсера и перемещать курсор в границах буфера. */
struct Cursor
{
    const char *text; /* Managed source, rooted by the parser object. */
    size_t size; /* Counted bytes. */
    size_t at; /* Current byte offset. */

    /* EN: Test an exact prefix at at. / RU: Сравнить префикс на позиции at. */
    bool starts(const char *prefix) const
    {
        const size_t count = std::strlen(prefix);
        return count <= size - at && !std::memcmp(text + at, prefix, count);
    }

    /* EN: Find a bounded delimiter. / RU: Найти разделитель в границах входа. */
    bool seek(const char *delimiter)
    {
        while (at < size && !starts(delimiter))
        {
            ++at;
        }
        return at < size;
    }
};


/* EN: Recognize the four XML spacing bytes. / RU: Распознать четыре пробельных байта XML. */
bool space(char ch)
{
    return ch == ' ' || ch == '\r' || ch == '\n' || ch == '\t';
}


/* EN: Skip XML spacing without crossing the end. / RU: Пропустить пробелы в границах входа. */
void skip_space(Cursor &cursor)
{
    while (cursor.at < cursor.size && space(cursor.text[cursor.at]))
    {
        ++cursor.at;
    }
}


/* [GC:] EN: Publish one token into the record that the caller retained.
 * RU: Записать токен в запись, удерживаемую вызывающим. */
FVM_Result publish(FVM_Object &tag, int kind, const char *text, size_t size, bool empty, FVM_Object *attributes)
{
    FVM_Value name, value;
    fvm_value_string(&name, "value");
    FVM_Result result = fvm_native_result(tag.owner, fvm_value_string_bytes(&value, text, size), &value);
    if (result == FVM_OK)
    {
        result = write_record(tag.owner, object(&tag), name, value);
    }
    const char *const fields[] = {"type", "empty", "attrs"};
    FVM_Value values[] = {number(kind), number(0), object(attributes)};
    fvm_value_boolean(&values[1], empty);
    for (size_t i = 0; result == FVM_OK && i < sizeof(fields) / sizeof(*fields); ++i)
    {
        fvm_value_string(&name, fields[i]);
        result = write_record(tag.owner, object(&tag), name, values[i]);
    }
    return result;
}


/* [GC:] EN: Decode the quoted attributes of one element, leaving the delimiter unconsumed.
 * RU: Декодировать атрибуты элемента, оставив курсор на разделителе. */
FVM_Result attributes(Cursor &cursor, FVM_Object &result, int &status)
{
    skip_space(cursor);
    while (cursor.at < cursor.size && cursor.text[cursor.at] != '>' && !cursor.starts("/>"))
    {
        const size_t first = cursor.at;
        while (cursor.at < cursor.size && !space(cursor.text[cursor.at]) &&
               std::strchr("=<>/", cursor.text[cursor.at]) == 0)
        {
            ++cursor.at;
        }
        const size_t length = cursor.at - first;
        skip_space(cursor);
        if (!length || cursor.at >= cursor.size || cursor.text[cursor.at++] != '=')
        {
            status = FVM_XML_STATUS_ATTRIBUTE;
            return FVM_OK;
        }
        skip_space(cursor);
        const char quote = cursor.at < cursor.size ? cursor.text[cursor.at++] : 0;
        if (quote != '"' && quote != '\'')
        {
            status = FVM_XML_STATUS_ATTRIBUTE;
            return FVM_OK;
        }
        const char delimiter[] = {quote, 0};
        const size_t value = cursor.at;
        if (!cursor.seek(delimiter))
        {
            status = FVM_XML_STATUS_ATTRIBUTE;
            return FVM_OK;
        }
        fvm_detail::vector<char> decoded;
        FVM_Result stored = fvm_xml::unescape(cursor.text + value, cursor.at - value, decoded);
        if (stored == FVM_OK)
        {
            const fvm_detail::string name(cursor.text + first, length);
            stored = fvm_xml::store_text(result.owner, &result, name, decoded.empty() ? "" : decoded.begin(), decoded.size());
        }
        if (stored != FVM_OK)
        {
            return stored;
        }
        ++cursor.at;
        skip_space(cursor);
    }
    return FVM_OK;
}


/* [GC:] EN: Read a start or end tag and retain its parsed attributes through publication.
 * RU: Прочитать начальный или конечный тег, удерживая атрибуты до публикации. */
FVM_Result element(Cursor &cursor, FVM_Object &tag, int &status)
{
    size_t first = ++cursor.at;
    if (cursor.at < cursor.size && cursor.text[cursor.at] == '/')
    {
        ++cursor.at;
    }
    const size_t name = cursor.at;
    while (cursor.at < cursor.size && !space(cursor.text[cursor.at]) &&
           std::strchr("<>/=", cursor.text[cursor.at]) == 0)
    {
        ++cursor.at;
    }
    if (name == cursor.at)
    {
        status = FVM_XML_STATUS_ELEMENT;
        return FVM_OK;
    }
    const size_t length = cursor.at - first;
    FVM_Object *attrs = 0;
    FVM_Result result = fvm_object_create(tag.owner, &attrs);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(tag.owner, attrs);
    attrs->resource_kind = FVM_RESOURCE_OBJECT;
    result = attributes(cursor, *attrs, status);
    if (result != FVM_OK || status)
    {
        return result;
    }
    const bool empty = cursor.starts("/>");
    if (cursor.at == cursor.size || (!empty && cursor.text[cursor.at] != '>'))
    {
        status = FVM_XML_STATUS_ELEMENT;
        return FVM_OK;
    }
    cursor.at += empty ? 2 : 1;
    return publish(tag, 1, cursor.text + first, length, empty, attrs);
}


/* [GC:] EN: Read one bounded text or markup item, skipping comments and optional blank text.
 * RU: Прочитать один текстовый элемент или тег, пропуская комментарии и необязательные пробелы. */
FVM_Result next(Cursor &cursor, bool ignore_white, FVM_Object &tag, int &status)
{
    while (cursor.at < cursor.size)
    {
        if (cursor.starts("<!--"))
        {
            cursor.at += 4;
            if (!cursor.seek("-->"))
            {
                status = FVM_XML_STATUS_COMMENT;
                return FVM_OK;
            }
            cursor.at += 3;
            continue;
        }
        if (cursor.starts("<![CDATA[") || cursor.starts("<?") || cursor.starts("<!DOCTYPE"))
        {
            const bool cdata = cursor.starts("<![CDATA[");
            const bool doctype = cursor.starts("<!DOCTYPE");
            const char *closer = cdata ? "]]>" : doctype ? ">" : "?>";
            const size_t first = cursor.at + (cdata ? 9 : doctype ? 0 : 2);
            cursor.at += cdata ? 9 : doctype ? 9 : 2;
            if (!cursor.seek(closer))
            {
                status = cdata ? FVM_XML_STATUS_CDATA : doctype ? FVM_XML_STATUS_DOCTYPE : FVM_XML_STATUS_PROLOG;
                return FVM_OK;
            }
            const size_t count = cursor.at - first + (doctype ? 1 : 0);
            cursor.at += std::strlen(closer);
            return publish(tag, cdata ? 4 : doctype ? 10 : 13, cursor.text + first, count, false, 0);
        }
        if (cursor.text[cursor.at] == '<')
        {
            return element(cursor, tag, status);
        }
        const size_t first = cursor.at;
        bool blank = true;
        while (cursor.at < cursor.size && cursor.text[cursor.at] != '<')
        {
            blank = blank && space(cursor.text[cursor.at]);
            ++cursor.at;
        }
        if (!ignore_white || !blank)
        {
            fvm_detail::vector<char> decoded;
            const FVM_Result result = fvm_xml::unescape(cursor.text + first, cursor.at - first, decoded);
            return result == FVM_OK ?
                publish(tag, 3, decoded.empty() ? "" : decoded.begin(), decoded.size(), false, 0) : result;
        }
    }
    status = -1;
    return FVM_OK;
}
}


/* [GC:] EN: Reset the parser or fill a managed XMLTag on the owning thread.
 * RU: Сбросить парсер или заполнить управляемый XMLTag в потоке владельца. */
FVM_Result parse_tokens(FVM_Object &parser, const FVM_Value &name, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = parser.owner;
    if (core_name(name, "startParse") && count == 2)
    {
        FVM_Value input = args[0], ignore = args[1];
        FVM_Result result = coerce(context, input, StringType, true);
        if (result == FVM_OK)
        {
            result = coerce(context, ignore, BooleanType);
        }
        if (result == FVM_OK)
        {
            if (fvm_value_string_size(&input) > FVM_XML_MAX_BYTES)
            {
                return raise_error(context, NativeRangeError, "XML source is too large", 2006);
            }
            result = fvm_native_result(context, FVM_OK, &input);
        }
        if (result == FVM_OK)
        {
            parser.indexed[LibraryFirst] = input;
            parser.indexed[LibrarySecond] = ignore;
            parser.indexed[LibraryThird] = number(0);
            fvm_value_undefined(&out);
        }
        return result;
    }
    if (!core_name(name, "getNext") || count != 1)
    {
        return FVM_NOT_FOUND;
    }
    if (record_value_id(context, args[0]) != NativeXMLTag)
    {
        return raise_error(context, NativeTypeError, "Expected XMLTag", FVM_AVM2_COERCION_ERROR);
    }
    const FVM_Value text = load_slot(&parser, LibraryFirst), at = load_slot(&parser, LibraryThird);
    Cursor cursor = {text.string, fvm_value_string_size(&text), static_cast<size_t>(at.number)};
    int status = 0;
    const FVM_Result result = next(cursor, load_slot(&parser, LibrarySecond).boolean != 0, *args[0].object, status);
    if (result == FVM_OK)
    {
        parser.indexed[LibraryThird] = number(static_cast<double>(status < 0 ? cursor.size : cursor.at));
        out = number(status);
    }
    return result;
}
}
