/* Copyright (c) 2026 bhgv
 * EN: Register serialized outline face sources through the same admission path as device fonts.
 * RU: Регистрация сериализованных контурных шрифтов через общий путь проверки.
 */
#include "text_embedded_font.hpp"
#include "text_embedded_font_constants.h"
#include "text_constants.h"
#include "../core/string_internal.hpp"
#include "../swf/retained_bytes.hpp"
#include "flashvm/font.h"
#include "flashvm/property.h"
#include "flashvm/standard_text.h"
#include <cstring>
#include <new>

namespace
{
typedef fvm_detail::map<fvm_detail::string, FVM_FontSource *> Sources; /* Context-owned font cache. */


/* EN: Derive a private content key. Font names and fallback aliases remain
 * in the style, so the same bytes occupy one cache slot.
 * RU: Вычислить закрытый ключ данных. Имена остаются в стиле, поэтому
 * одинаковый шрифт занимает одну ячейку кэша. */
fvm_detail::string outline_key(const unsigned char *bytes, size_t size)
{
    unsigned long hash = FVM_TEXT_FACE_HASH_START;
    for (size_t i = 0; i < size; ++i)
    {
        hash = ((hash ^ bytes[i]) * FVM_TEXT_FACE_HASH_FACTOR) & FVM_TEXT_FACE_HASH_MASK;
    }
    char key[FVM_TEXT_EMBEDDED_KEY_BYTES];
    key[0] = 0;
    key[1] = (char)FVM_TEXT_EMBEDDED_KEY_TAG;
    for (unsigned int i = 0; i < 4; ++i)
    {
        key[2 + i] = (char)(hash >> (8 * i));
    }
    return fvm_detail::string(key, sizeof(key));
}
}


/* EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Result fvm_text_register_source(FVM_Context *context, const fvm_detail::string &key,
    const char *default_name, const void *bytes, size_t size, long index)
{
    if (context->fonts.find(key) != context->fonts.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (size > FVM_TEXT_FONT_MAX_BYTES || context->fonts.size() >= FVM_TEXT_FONT_MAX_FACES)
    {
        return FVM_UNSUPPORTED;
    }
    size_t total = size;
    for (Sources::const_iterator i = context->fonts.begin(); i != context->fonts.end(); ++i)
    {
        if (total > FVM_TEXT_FONT_MAX_BYTES - i->second->bytes.size())
        {
            return FVM_UNSUPPORTED;
        }
        total += i->second->bytes.size();
    }
    FVM_FontSource *source = 0;
    try
    {
        FVM_Font *test = 0;
        const FVM_Result result = fvm_font_read(bytes, size, index == FVM_TEXT_EMBEDDED_FACE_INDEX ? 0 : index, 12, &test);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_font_destroy(test);
        source = new FVM_FontSource;
        source->index = index;
        source->bytes.resize(size);
        std::memcpy(source->bytes.begin(), bytes, size);
        fvm_detail::string default_face = context->default_font;
        if (default_name && default_face.empty())
        {
            default_face = default_name;
        }
        context->fonts[key] = source;
        context->default_font.swap(default_face);
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        delete source;
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Result fvm_text_register_embedded_source(FVM_Context *context, const fvm_detail::string &name,
    unsigned int variant, const unsigned char *bytes, size_t size, fvm_detail::string &key)
{
    if (name.empty() || name.size() > FVM_TEXT_FONT_MAX_NAME || std::memchr(name.c_str(), 0, name.size()) ||
        !bytes || !size || size > FVM_TEXT_FONT_MAX_BYTES || (variant & ~FVM_TEXT_FONT_VARIANTS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        key = outline_key(bytes, size);
        const Sources::const_iterator existing = context->fonts.find(key);
        if (existing == context->fonts.end())
        {
            return fvm_text_register_source(context, key, 0, bytes, size, FVM_TEXT_EMBEDDED_FACE_INDEX);
        }
        const FVM_FontSource &source = *existing->second;
        return source.index == FVM_TEXT_EMBEDDED_FACE_INDEX && source.bytes.size() == size &&
            !std::memcmp(source.bytes.begin(), bytes, size) ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


namespace
{
typedef fvm_detail::map<fvm_detail::string, FVM_Value> Values; /* Raw properties of the managed face. */
typedef fvm_detail::map<unsigned long, FVM_Value> Faces; /* Raw catalog entries keyed by SWF ID. */


/* [GC:] EN: Read an own object link in the same context, bypassing ActionScript.
 * RU: Получить собственную ссылку в том же контексте без выполнения ActionScript. */
FVM_Object *object_link(const FVM_Object *source, const char *name)
{
    if (!source)
    {
        return 0;
    }
    const Values::const_iterator value = source->properties.find(name);
    return value != source->properties.end() && value->second.type == FVM_VALUE_OBJECT &&
        value->second.object && value->second.object->owner == source->owner ? value->second.object : 0;
}


/* [GC:] EN: Open the portable outline bytes under a public family/style.
 * RU: Открыть переносимые данные контуров под именем семейства и стилем. */
FVM_Result open_face(FVM_Context *context, FVM_Object *face, const fvm_detail::string &name,
    unsigned int variant, fvm_detail::string &key)
{
    if (!face || face->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Faces::const_iterator entry = face->indexed.find(0);
    if (entry == face->indexed.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::vector<unsigned char> bytes;
        const FVM_Result result = fvm_swf::load_block(entry->second, FVM_TEXT_FONT_MAX_BYTES, bytes);
        return result == FVM_OK ?
            fvm_text_register_embedded_source(context, name, variant, bytes.begin(), bytes.size(), key) : result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN: Fold ASCII family-name characters without relying on process locale.
 * RU: Привести буквы ASCII в имени семейства без зависимости от локали процесса. */
unsigned char lower(unsigned char value)
{
    return value >= 'A' && value <= 'Z' ? (unsigned char)(value + ('a' - 'A')) : value;
}


/* EN: Match a counted family name with ASCII case folding.
 * RU: Сравнить имена семейств заданной длины без учёта регистра ASCII. */
bool matches(const char *value, size_t size, const fvm_detail::string &name)
{
    if (size != name.size())
    {
        return false;
    }
    for (size_t i = 0; i < name.size(); ++i)
    {
        if (lower((unsigned char)value[i]) != lower((unsigned char)name[i]))
        {
            return false;
        }
    }
    return true;
}


/* EN: Match the candidate face's explicit variant against the requested style.
 * RU: Сопоставить записанное начертание шрифта с запрошенным. */
bool matches_variant(const FVM_Object *face, unsigned int variant)
{
    const Values::const_iterator style = face->properties.find("variant");
    return face->properties.find(FVM_TEXT_FACE_CFF_KEY) == face->properties.end() &&
        style != face->properties.end() && style->second.type == FVM_VALUE_NUMBER && style->second.number == variant;
}


/* [GC:] EN: Look up a shared face in the same context by linkage and variant.
 * Prefer an exact name when spellings differ only by ASCII case.
 * RU: Найти общий шрифт в текущем контексте по имени связи и начертанию.
 * При различиях только в регистре ASCII предпочесть точное написание. */
FVM_Object *find_linked_face(FVM_Object *catalog, const fvm_detail::string &name, unsigned int variant)
{
    const FVM_Object *names = object_link(catalog, FVM_TEXT_CATALOG_LINKAGE_KEY);
    if (!names)
    {
        return 0;
    }
    const Values &aliases = names->properties;
    Values::const_iterator selected = aliases.end();
    for (Values::const_iterator i = aliases.begin(); i != aliases.end(); ++i)
    {
        if (!matches(i->first.c_str(), i->first.size(), name) || i->second.type != FVM_VALUE_OBJECT ||
            !i->second.object || i->second.object->owner != catalog->owner || !matches_variant(i->second.object, variant))
        {
            continue;
        }
        if (i->first == name)
        {
            return i->second.object;
        }
        if (selected == aliases.end() || std::memcmp(i->first.c_str(), selected->first.c_str(), name.size()) < 0)
        {
            selected = i;
        }
    }
    return selected == aliases.end() ? 0 : selected->second.object;
}


/* [GC:] EN: Borrow the first matching face by character or registration order.
 * RU: Получить первое подходящее начертание в порядке ID или регистрации. */
FVM_Object *find_outline(FVM_Object *catalog, const fvm_detail::string &name, unsigned int variant)
{
    if (!catalog)
    {
        return 0;
    }
    FVM_Object *selected = 0;
    unsigned long id = 0;
    for (Faces::const_iterator i = catalog->indexed.begin(); i != catalog->indexed.end(); ++i)
    {
        if ((id && i->first >= id) || i->second.type != FVM_VALUE_OBJECT || !i->second.object ||
            i->second.object->owner != catalog->owner)
        {
            continue;
        }
        FVM_Object *face = i->second.object;
        const Values::const_iterator family = face->properties.find("name");
        if (family != face->properties.end() && family->second.type == FVM_VALUE_STRING &&
            matches(family->second.string, fvm_string_size(family->second), name) && matches_variant(face, variant))
        {
            selected = face;
            id = i->first;
        }
    }
    return selected ? selected : find_linked_face(catalog, name, variant);
}
}


/* [GC:] EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Result fvm_text_open_outline_template(FVM_Context *context, FVM_Object *face, fvm_detail::string &name,
    unsigned int &variant, fvm_detail::string &key)
{
    if (!face || face->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Values::const_iterator family = face->properties.find("name"), style = face->properties.find("variant");
    if (family == face->properties.end() || family->second.type != FVM_VALUE_STRING ||
        style == face->properties.end() || style->second.type != FVM_VALUE_NUMBER ||
        !(style->second.number >= 0 && style->second.number <= FVM_TEXT_FONT_VARIANTS))
    {
        return FVM_INVALID_ARGUMENT;
    }
    variant = (unsigned int)style->second.number;
    if (variant != style->second.number)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        name = fvm_detail::string(family->second.string, fvm_string_size(family->second));
        return open_face(context, face, name, variant, key);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Object *fvm_text_catalog(const FVM_Object *field)
{
    return object_link(field, FVM_TEXT_FIELD_CATALOG_KEY);
}


/* [GC:] EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Object *fvm_text_clip_catalog(const FVM_Object *clip_state)
{
    return object_link(object_link(clip_state, "library"), FVM_TEXT_LIBRARY_CATALOG_KEY);
}


/* [GC:] EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
void fvm_text_bind_catalog(FVM_Object *field, FVM_Object *clip_state, bool embedded)
{
    FVM_Object *catalog = fvm_text_clip_catalog(clip_state);
    if (catalog)
    {
        FVM_Value value;
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = catalog;
        field->properties[FVM_TEXT_FIELD_CATALOG_KEY] = value;
        field->attributes[FVM_TEXT_FIELD_CATALOG_KEY] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
        fvm_value_boolean(&value, embedded);
        field->properties[FVM_TEXT_FIELD_EMBED_MODE_KEY] = value;
        field->attributes[FVM_TEXT_FIELD_EMBED_MODE_KEY] = FVM_PROPERTY_BUILTIN_FLAGS | FVM_PROPERTY_READ_ONLY;
    }
}


/* [GC:] EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Result fvm_text_resolve_outline(FVM_Context *context, FVM_Object *catalog, const fvm_detail::string &name,
    unsigned int variant, bool missing_only, fvm_detail::string &key)
{
    FVM_Object *registry = context->avm2_font_registry;
    if ((catalog && catalog->owner != context) || (!catalog && !registry))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Object *face = missing_only ? 0 : find_outline(catalog, name, variant);
    if (!face && !missing_only)
    {
        face = find_outline(registry, name, variant);
    }
    return open_face(context, face ? face : object_link(catalog ? catalog : registry, FVM_TEXT_CATALOG_MISSING_KEY),
                    name, variant, key);
}
