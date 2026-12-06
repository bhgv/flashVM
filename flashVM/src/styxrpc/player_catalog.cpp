/* Copyright (c) 2026 bhgv
 * EN: Copy pre-script AVM1 declarations into the paired IDE catalogue.
 * RU: Копировать объявления AVM1 в каталог парной IDE до запуска скриптов.
 */
#include "player_catalog.h"
#include "../core/runtime.hpp"
#include "flashvm/property.h"
#include <cstdlib>
#include <cstring>
#include <new>

namespace
{

typedef fvm_detail::map<fvm_detail::string, const char *> Entries; /* Exact qualified name to presentation category. */
typedef fvm_detail::map<fvm_detail::string, FVM_Value> Values;    /* Borrowed named data properties. */
typedef fvm_detail::map<fvm_detail::string, FVM_NativeEntry> Native; /* Borrowed method or constructor tables. */


/* EN: Append a borrowed native span to owned catalogue text.
 * RU: Добавить заимствованный блок в собственный текст каталога. */
void append(fvm_detail::vector<char> &text, const char *bytes, size_t size)
{
    size_t start = text.size();
    text.resize(start + size);
    if (size)
    {
        std::memcpy(text.begin() + start, bytes, size);
    }
}


/* EN: Join one qualified identifier or append a namespace separator.
 * RU: Соединить части полного имени или добавить разделитель пространства имён. */
fvm_detail::string qualify(const fvm_detail::string &prefix, const fvm_detail::string &name)
{
    fvm_detail::vector<char> text;
    append(text, prefix.c_str(), prefix.size());
    append(text, name.c_str(), name.size());
    return fvm_detail::string(text.begin(), text.size());
}


/* EN: Keep public identifier spellings. Control or internal names cannot become catalogue rows.
 * RU: Принимать публичные идентификаторы. Служебные имена и управляющие символы пропускать. */
bool identifier(const fvm_detail::string &name)
{
    if (name.empty() || name[0] == '$' || (name.size() >= 2 && name[0] == '_' && name[1] == '_') ||
        name == "constructor" || name == "prototype")
    {
        return false;
    }
    for (size_t i = 0; i < name.size(); ++i)
    {
        unsigned char c = name[i];
        if (!(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z') &&
            !(i && c >= '0' && c <= '9') && c != '_' && c != '$')
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Read raw members and prototypes of installed namespaces/classes.
 * Borrowed objects stay rooted here. Never call a getter or constructor.
 * RU: Читать собственные поля и прототипы установленных классов. Объекты
 * остаются закреплёнными. Геттеры и конструкторы не вызываются. */
void catalogue(Entries &rows, const Native &constructors, const FVM_Object *object,
               const fvm_detail::string &prefix, unsigned depth, bool instances)
{
    if (!object || depth > 5)
    {
        return;
    }
    for (Native::const_iterator it = object->methods.begin(); it != object->methods.end(); ++it)
    {
        if (identifier(it->first))
        {
            rows[qualify(prefix, it->first)] = prefix.empty() ? "function" : "method";
        }
    }
    for (fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::const_iterator it = object->accessors.begin();
         it != object->accessors.end(); ++it)
    {
        if (identifier(it->first))
        {
            rows[qualify(prefix, it->first)] = "property";
        }
    }
    for (Values::const_iterator it = object->properties.begin(); it != object->properties.end(); ++it)
    {
        if (!identifier(it->first) || it->first == "_global")
        {
            continue;
        }
        fvm_detail::string full = qualify(prefix, it->first);
        const FVM_Value &value = it->second;
        if (!instances && value.type == FVM_VALUE_OBJECT && value.object)
        {
            const FVM_Object *member = value.object;
            bool constructor = constructors.find(full) != constructors.end() || member->constructable.callback;
            if (!constructor && member->invocable.callback)
            {
                rows[full] = prefix.empty() ? "function" : "method";
                continue;
            }
            rows[full] = constructor ? "class" : "object";
            fvm_detail::string child = qualify(full, ".");
            Values::const_iterator prototype = member->properties.find("prototype");
            if (prototype != member->properties.end() && prototype->second.type == FVM_VALUE_OBJECT)
            {
                catalogue(rows, constructors, prototype->second.object, child, depth + 1, true);
            }
            catalogue(rows, constructors, member, child, depth + 1, false);
        }
        else if (rows.find(full) == rows.end())
        {
            fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags = object->attributes.find(it->first);
            bool readonly = flags != object->attributes.end() && (flags->second & FVM_PROPERTY_READ_ONLY);
            rows[full] = readonly ? "constant" : "property";
        }
    }
}


/* EN: Honour the IDE override, then take the first configured message locale.
 * RU: Использовать настройку IDE, затем первый заданный язык сообщений. */
const char *language()
{
    const char *names[] = {"FVM_IDE_LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        const char *name = std::getenv(names[i]);
        if (name && *name)
        {
            return !std::strncmp(name, "ru", 2) ? "ru" : "en";
        }
    }
    return "en";
}

}


/* EN/RU: See player_catalog.h. / См. player_catalog.h. */
extern "C" FVM_Result fvm_paired_catalog_install(FVM_Context *context, FVM_Object *input)
{
    try
    {
        FVM_Value value;
        fvm_value_string(&value, language());
        FVM_Result status = fvm_object_set(context, input, "language", &value);
        if (status != FVM_OK)
        {
            return status;
        }
        Entries rows;
        for (Native::const_iterator it = context->functions.begin(); it != context->functions.end(); ++it)
        {
            if (identifier(it->first))
            {
                rows[it->first] = "function";
            }
        }
        catalogue(rows, context->constructors, context->global, "", 0, false);
        fvm_detail::vector<char> text;
        for (Entries::const_iterator it = rows.begin(); it != rows.end(); ++it)
        {
            append(text, it->first.c_str(), it->first.size());
            append(text, "\t", 1);
            append(text, it->second, std::strlen(it->second));
            append(text, "\n", 1);
        }
        fvm_value_string_bytes(&value, text.size() ? text.begin() : "", text.size());
        return fvm_object_set(context, input, "builtinCatalog", &value);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
