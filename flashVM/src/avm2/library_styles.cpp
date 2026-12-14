/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep an owner-local CSS rule table with copied ActionScript style objects.
 * RU: Хранить таблицу CSS владельца с копиями объектов стилей ActionScript.
 */
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "library_services.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "script.hpp"
#include "../standard/base_state.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Trim the outer ASCII whitespace of a counted CSS fragment.
 * RU: Удалить внешние пробелы ASCII у фрагмента CSS заданной длины. */
fvm_detail::string trim(const char *text, size_t first, size_t last)
{
    while (first < last && text[first] && std::strchr(" \t\r\n\f", text[first]))
    {
        ++first;
    }
    while (first < last && text[last - 1] && std::strchr(" \t\r\n\f", text[last - 1]))
    {
        --last;
    }
    return fvm_detail::string(text + first, last - first);
}


/* EN: Normalize selector spelling or convert a CSS property to ActionScript camel case.
 * RU: Нормализовать селектор либо преобразовать имя свойства CSS в запись ActionScript. */
fvm_detail::string normalize(const fvm_detail::string &word, bool property)
{
    fvm_detail::vector<char> result;
    bool upper = false;
    for (size_t i = 0; i < word.size(); ++i)
    {
        char ch = word[i];
        if (property && ch == '-')
        {
            upper = true;
            continue;
        }
        if (ch >= 'A' && ch <= 'Z')
        {
            ch += 'a' - 'A';
        }
        if (upper && ch >= 'a' && ch <= 'z')
        {
            ch -= 'a' - 'A';
        }
        upper = false;
        result.push_back(ch);
    }
    return fvm_detail::string(result.empty() ? "" : result.begin(), result.size());
}


/* [GC:] EN: Copy data properties into a fresh object. Copies deliberately share managed values.
 * RU: Копировать свойства данных в новый объект, сохраняя управляемые значения. */
FVM_Result copy_style(FVM_Context *context, FVM_Object *source, FVM_Value &out)
{
    FVM_Object *copy = 0;
    const FVM_Result result = fvm_object_create(context, &copy);
    if (result == FVM_OK)
    {
        copy->resource_kind = FVM_RESOURCE_OBJECT;
        copy->properties = source->properties;
        out = object(copy);
    }
    return result;
}


/* EN: Scan to a separator outside quotes and parenthesized CSS values.
 * RU: Найти разделитель вне кавычек и круглых скобок в значении CSS. */
size_t separator(const char *text, size_t at, size_t end, const char *tokens)
{
    char quote = 0;
    size_t level = 0;
    for (; at < end; ++at)
    {
        const char ch = text[at];
        if (ch == '\\' && at + 1 < end)
        {
            ++at;
        }
        else if (quote)
        {
            if (ch == quote)
            {
                quote = 0;
            }
        }
        else if (ch == '"' || ch == '\'')
        {
            quote = ch;
        }
        else if (ch == '(')
        {
            ++level;
        }
        else if (ch == ')' && level)
        {
            --level;
        }
        else if (!level && ch && std::strchr(tokens, ch))
        {
            break;
        }
    }
    return at;
}


/* [GC:] EN: Parse all declarations of one rule into a private rooted table.
 * RU: Разобрать объявления одного правила в удерживаемую служебную таблицу. */
FVM_Result declarations(FVM_Object &rule, const char *text, size_t first, size_t last)
{
    while (first < last)
    {
        const size_t end = separator(text, first, last, ";");
        const size_t colon = separator(text, first, end, ":");
        if (colon < end)
        {
            const fvm_detail::string key = normalize(trim(text, first, colon), true);
            const fvm_detail::string value = trim(text, colon + 1, end);
            if (!key.empty() && !value.empty())
            {
                FVM_Value managed;
                FVM_Result result = fvm_value_string_bytes(&managed, value.c_str(), value.size());
                result = fvm_native_result(rule.owner, result, &managed);
                if (result != FVM_OK)
                {
                    return result;
                }
                rule.properties[key] = managed;
            }
        }
        first = end < last ? end + 1 : last;
    }
    return FVM_OK;
}


/* [GC:] EN: Build CSS rule objects under the script's work budget and publish them as one update.
 * RU: Создать правила CSS в пределах бюджета скрипта и опубликовать одним изменением. */
FVM_Result parse(Script &script, FVM_Object &sheet, const FVM_Value &text)
{
    const size_t length = fvm_value_string_size(&text);
    if (length > 1024UL * 1024UL)
    {
        return FVM_UNSUPPORTED;
    }
    fvm_detail::vector<char> cleaned;
    for (size_t i = 0; i < length; ++i)
    {
        if (text.string[i] == '/' && i + 1 < length && text.string[i + 1] == '*')
        {
            i += 2;
            while (i + 1 < length && (text.string[i] != '*' || text.string[i + 1] != '/'))
            {
                ++i;
            }
            if (i + 1 >= length)
            {
                return FVM_OK;
            }
            ++i;
            cleaned.push_back(' ');
        }
        else
        {
            cleaned.push_back(text.string[i]);
        }
    }
    FVM_Object *staged = 0;
    FVM_Result result = fvm_object_create(script.context, &staged);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(script.context, staged);
    staged->properties = sheet.properties;
    const char *css = cleaned.empty() ? "" : cleaned.begin();
    const size_t size = cleaned.size();
    size_t first = 0;
    while (result == FVM_OK && first < size)
    {
        result = script.work.step();
        const size_t start = separator(css, first, size, "{");
        const size_t end = start < size ? separator(css, start + 1, size, "}") : size;
        if (result != FVM_OK || end == size)
        {
            break;
        }
        FVM_Object *rule = 0;
        result = fvm_object_create(script.context, &rule);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope rule_root(script.context, rule);
        result = declarations(*rule, css, start + 1, end);
        for (size_t at = first; result == FVM_OK && at < start;)
        {
            const size_t split = separator(css, at, start, ",");
            const fvm_detail::string key = normalize(trim(css, at, split), false);
            if (!key.empty() && key[0] != '@')
            {
                staged->properties[key] = object(rule);
            }
            at = split + 1;
        }
        first = end + 1;
    }
    if (result == FVM_OK)
    {
        sheet.properties.swap(staged->properties);
    }
    return result;
}
}


/* [GC:] EN: Return an independent Array of registered selector names.
 * RU: Вернуть независимый массив имён зарегистрированных селекторов. */
FVM_Result read_styles(FVM_Context *context, FVM_Object &sheet, const FVM_Value &name, FVM_Value &out)
{
    if (!core_name(name, "styleNames"))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *array = 0;
    FVM_Result result = fvm_array_create_like(context, 0, static_cast<unsigned long>(sheet.properties.size()), &array, true);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, array);
    unsigned long index = 0;
    for (Properties::const_iterator it = sheet.properties.begin(); result == FVM_OK && it != sheet.properties.end(); ++it)
    {
        FVM_Value key;
        result = fvm_value_string_bytes(&key, it->first.c_str(), it->first.size());
        result = fvm_native_result(context, result, &key);
        if (result == FVM_OK)
        {
            array->indexed[index++] = key;
        }
    }
    if (result == FVM_OK)
    {
        out = object(array);
    }
    return result;
}


/* EN: Return the declared arity for an implemented CSS method.
 * RU: Вернуть заявленную арность реализованного метода CSS. */
size_t styles_arity(const FVM_Value &name)
{
    if (core_name(name, "clear"))
    {
        return 0;
    }
    if (core_name(name, "setStyle"))
    {
        return 2;
    }
    return core_name(name, "getStyle") || core_name(name, "parseCSS") ? 1 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN: Read or change the CSS table, keeping script-owned objects separate from stored rules.
 * RU: Прочитать или изменить таблицу CSS, отделяя объекты скрипта от сохранённых правил. */
FVM_Result call_styles(Script &script, FVM_Object &sheet, const FVM_Value &name, size_t count,
                       const FVM_Value *args, FVM_Value &out)
{
    if (count != styles_arity(name))
    {
        return FVM_NOT_FOUND;
    }
    fvm_value_undefined(&out);
    if (!count)
    {
        sheet.properties.clear();
        return FVM_OK;
    }
    FVM_Value text = args[0];
    const FVM_Result result = coerce(script.context, text, StringType, true);
    if (result != FVM_OK)
    {
        return result;
    }
    if (core_name(name, "parseCSS"))
    {
        return parse(script, sheet, text);
    }
    const fvm_detail::string key = normalize(fvm_detail::string(text.string, fvm_value_string_size(&text)), false);
    if (count == 1)
    {
        const Properties::const_iterator style = sheet.properties.find(key);
        if (style == sheet.properties.end())
        {
            out = object(0);
            return FVM_OK;
        }
        return copy_style(script.context, style->second.object, out);
    }
    if (args[1].type == FVM_VALUE_NULL)
    {
        sheet.properties.erase(key);
        return FVM_OK;
    }
    if (args[1].type != FVM_VALUE_OBJECT)
    {
        return raise_error(script.context, NativeTypeError, "Expected a style object", 1034);
    }
    FVM_Value copy;
    const FVM_Result copied = copy_style(script.context, args[1].object, copy);
    if (copied == FVM_OK)
    {
        sheet.properties[key] = copy;
    }
    return copied;
}
}
