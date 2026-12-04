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
#include "flashvm/standard_text.h"
#include <cstring>
#include <new>

namespace
{
typedef fvm_detail::map<fvm_detail::string, FVM_FontSource *> Sources; /* Context-owned font cache. */


/* EN: Derive a private key of the public family, style and source contents.
 * RU: Вычислить закрытый ключ по имени семейства, стилю и содержимому. */
fvm_detail::string outline_key(const fvm_detail::string &name, unsigned int variant,
    const unsigned char *bytes, size_t size)
{
    unsigned long hash = FVM_TEXT_FACE_HASH_START;
    for (size_t i = 0; i < size; ++i)
    {
        hash = ((hash ^ bytes[i]) * FVM_TEXT_FACE_HASH_FACTOR) & FVM_TEXT_FACE_HASH_MASK;
    }
    char key[FVM_TEXT_FONT_MAX_NAME + FVM_TEXT_EMBEDDED_KEY_BYTES];
    key[0] = 0;
    key[1] = (char)(FVM_TEXT_EMBEDDED_KEY_TAG | variant);
    for (unsigned int i = 0; i < 4; ++i)
    {
        key[2 + i] = (char)(hash >> (8 * i));
    }
    std::memcpy(key + FVM_TEXT_EMBEDDED_KEY_BYTES, name.c_str(), name.size());
    return fvm_detail::string(key, name.size() + FVM_TEXT_EMBEDDED_KEY_BYTES);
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
        key = outline_key(name, variant, bytes, size);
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


/* [GC:] EN/RU: See text_embedded_font.hpp. / См. text_embedded_font.hpp. */
FVM_Result fvm_text_open_outline_template(FVM_Context *context, FVM_Object *face, fvm_detail::string &name,
    unsigned int &variant, fvm_detail::string &key)
{
    if (!face || face->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator family = face->properties.find("name");
    const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator style = face->properties.find("variant");
    const fvm_detail::map<unsigned long, FVM_Value>::const_iterator entry = face->indexed.find(0);
    if (family == face->properties.end() || family->second.type != FVM_VALUE_STRING ||
        style == face->properties.end() || style->second.type != FVM_VALUE_NUMBER ||
        !(style->second.number >= 0 && style->second.number <= FVM_TEXT_FONT_VARIANTS) ||
        entry == face->indexed.end())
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
        fvm_detail::vector<unsigned char> bytes;
        const FVM_Result result = fvm_swf::load_block(entry->second, FVM_TEXT_FONT_MAX_BYTES, bytes);
        if (result != FVM_OK)
        {
            return result;
        }
        name = fvm_detail::string(family->second.string, fvm_string_size(family->second));
        return fvm_text_register_embedded_source(context, name, variant, bytes.begin(), bytes.size(), key);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
