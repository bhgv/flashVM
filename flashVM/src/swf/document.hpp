/* Copyright (c) 2026 bhgv
 * EN: Validate root SWF authoring metadata without allocating or changing host policy.
 * RU: Проверка метаданных корня SWF без выделений и изменения политики хоста.
 */
#ifndef FVM_SWF_DOCUMENT_HPP
#define FVM_SWF_DOCUMENT_HPP /* Guard for shared document-tag validation. */
#include "flashvm/flashvm.h"
#include "format_constants.h"
#include "scene_labels.hpp"
#include "../avm2/abc.hpp"
#include "../core/unicode_constants.h"
#include <cstring>


/* Borrowed root-document data remains valid while its canonical decoded bytes remain alive. */
struct FVM_SWFDocument
{
    bool attributes_present;       /* Whether one first-position FileAttributes tag was read. */
    unsigned long attributes;      /* Supported attributes including the requested network preference. */
    bool protected_movie;          /* Protect marks editing restrictions, without blocking playback. */
    bool script_limits_present;     /* Whether the movie supplies authored script limits. */
    unsigned int recursion_limit;   /* Authored maximum nesting advisory value. */
    unsigned int script_timeout;    /* Authored timeout in seconds for host inspection. */
    bool metadata_present;         /* Distinguish an empty metadata string from no Metadata tag. */
    const char *metadata;          /* Borrowed UTF-8 bytes excluding the final terminator. */
    size_t metadata_size;          /* Complete metadata byte count. */
    unsigned int debugger_tag;     /* Last authoring debugger tag; zero means absent. */
    const char *debugger_password; /* Borrowed password/hash bytes, never an external debugger command. */
    size_t debugger_password_size; /* Count excluding its final NUL. */
    const char *root_class;         /* Borrowed class name for the main timeline, if declared. */
    bool character_classes;        /* A SymbolClass record links an authored dictionary character. */
    const unsigned char *debug_id; /* Borrowed opaque DebugID, or null when absent. */
    const unsigned char *scene_labels; /* Borrowed checked SWF 9 scene and label payload. */
    size_t scene_label_size;          /* Length of the scene and label payload. */


    /* Start without any document tags or borrowed spans. */
    FVM_SWFDocument()
        : attributes_present(false), attributes(0), protected_movie(false), script_limits_present(false),
          recursion_limit(0), script_timeout(0), metadata_present(false), metadata(0), metadata_size(0),
          debugger_tag(0), debugger_password(0), debugger_password_size(0), root_class(0),
          character_classes(false), debug_id(0), scene_labels(0), scene_label_size(0)
    {
    }
};


/* Validate UTF-8 scalar encoding without allocating or parsing XML. */
inline bool fvm_swf_metadata_utf8(const unsigned char *p, size_t size)
{
    for (size_t i = 0; i < size;)
    {
        unsigned int first = p[i++], count = 0;
        unsigned long code = 0, minimum = 0;
        if (first < FVM_UTF8_ASCII_LIMIT)
        {
            continue;
        }
        if (first >= FVM_UTF8_TWO_BYTE_LEAD_MIN && first <= FVM_UTF8_TWO_BYTE_LEAD_MAX)
        {
            count = 1;
            code = first & FVM_UTF8_TWO_BYTE_PAYLOAD_MASK;
            minimum = FVM_UTF8_TWO_BYTE_SCALAR_MIN;
        }
        else if (first >= FVM_UTF8_THREE_BYTE_LEAD_MIN && first <= FVM_UTF8_THREE_BYTE_LEAD_MAX)
        {
            count = 2;
            code = first & FVM_UTF8_THREE_BYTE_PAYLOAD_MASK;
            minimum = FVM_UTF8_THREE_BYTE_SCALAR_MIN;
        }
        else if (first >= FVM_UTF8_FOUR_BYTE_LEAD_MIN && first <= FVM_UTF8_FOUR_BYTE_LEAD_MAX)
        {
            count = 3;
            code = first & FVM_UTF8_FOUR_BYTE_PAYLOAD_MASK;
            minimum = FVM_UTF8_FOUR_BYTE_SCALAR_MIN;
        }
        else
        {
            return false;
        }
        if (count > size - i)
        {
            return false;
        }
        while (count--)
        {
            unsigned int next = p[i++];
            if ((next & FVM_UTF8_CONTINUATION_CLASS_MASK) != FVM_UTF8_CONTINUATION_MARKER)
            {
                return false;
            }
            code = (code << FVM_UTF8_CONTINUATION_PAYLOAD_BITS) | (next & FVM_UTF8_CONTINUATION_PAYLOAD_MASK);
        }
        if (code < minimum || code > FVM_UNICODE_SCALAR_MAX ||
            (code >= FVM_UNICODE_SURROGATE_MIN && code <= FVM_UNICODE_SURROGATE_MAX))
        {
            return false;
        }
    }
    return true;
}


/* EN: One checked SymbolClass pair borrowing its encoded class name.
 * RU: Проверенная пара SymbolClass с заимствованным именем. */
struct FVM_SWFSymbolClass
{
    unsigned int id;   /* Character ID, including zero for the root. */
    const char *name;  /* NUL-terminated UTF-8 class name. */
};


/* EN: Read a pair at cursor, leaving cursor and out unchanged on failure.
 * RU: Прочитать пару с позиции cursor, сохранив cursor и out при ошибке. */
inline FVM_Result fvm_swf_next_symbol_class(const unsigned char *p, size_t size, size_t &cursor,
                                           FVM_SWFSymbolClass &out)
{
    if (cursor > size || size - cursor < 3)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t name = cursor + 2;
    const unsigned char *end = static_cast<const unsigned char *>(std::memchr(p + name, 0, size - name));
    if (!end || end == p + name || !fvm_swf_metadata_utf8(p + name, static_cast<size_t>(end - p - name)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    out.id = p[cursor] | (static_cast<unsigned int>(p[cursor + 1]) << 8);
    out.name = reinterpret_cast<const char *>(p + name);
    cursor = static_cast<size_t>(end - p) + 1;
    return FVM_OK;
}


/* EN: Validate all SymbolClass records and retain the root class on success.
 * RU: Проверить все записи SymbolClass и при успехе сохранить класс корня. */
inline FVM_Result fvm_swf_symbol_classes(const unsigned char *p, size_t size, FVM_SWFDocument &document)
{
    if (size < 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const unsigned int count = p[0] | ((unsigned int)p[1] << 8);
    size_t at = 2;
    const char *root = document.root_class;
    bool characters = document.character_classes;
    for (unsigned int i = 0; i < count; ++i)
    {
        FVM_SWFSymbolClass binding;
        if (fvm_swf_next_symbol_class(p, size, at, binding) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (!binding.id)
        {
            if (root)
            {
                return FVM_INVALID_ARGUMENT;
            }
            root = binding.name;
        }
        else
        {
            characters = true;
        }
    }
    if (at != size)
    {
        return FVM_INVALID_ARGUMENT;
    }
    document.root_class = root;
    document.character_classes = characters;
    return FVM_OK;
}


/* EN: Borrow the header and checked layout of a parsed ABC tag.
 * RU: Заголовок и проверенная структура тега ABC без копирования. */
struct FVM_SWFABC
{
    const unsigned char *data; /* Borrowed ABC payload, excluding the tag prefix. */
    size_t size;               /* Size of data in bytes. */
    bool lazy;                 /* The tag declares definitions for lazy initialization. */
    FVM_ABCLayout layout;      /* Verified table positions in data. */
};


/* EN: Inspect one root tag using the movie version and current metadata state.
 * Borrow the payload until the importer has copied the data it needs. Unknown
 * tags are left to the timeline reader.
 * RU: Проверить один тег корня с учётом версии и текущих метаданных.
 * Данные заимствуются до копирования импортёром. Остальные теги разбирает шкала. */
inline FVM_Result
fvm_swf_document_tag(unsigned int tag, unsigned int version, const unsigned char *p, size_t size, bool first,
                     FVM_SWFDocument &document, FVM_SWFABC *abc = 0, unsigned int frames = 0)
{
    if (tag == FVM_SWF_TAG_FILE_ATTRIBUTES)
    {
        if (!first || document.attributes_present || size != FVM_SWF_FILE_ATTRIBUTES_BYTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned long flags = (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) |
                              ((unsigned long)p[3] << 24);
        if (flags & ~FVM_SWF_FILE_ATTRIBUTES_VALID_FLAGS)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned long recognized = FVM_SWF_FILE_ATTRIBUTES_PLAYBACK_FLAGS |
            (version >= FVM_SWF_ABC_MIN_VERSION ? FVM_SWF_FILE_ATTRIBUTES_AS3 : 0UL) |
            (version >= FVM_SWF_VERSION_10 ? FVM_SWF_FILE_ATTRIBUTES_RENDER_HINTS : 0UL);
        if (flags & ~recognized)
        {
            return FVM_UNSUPPORTED;
        }
        document.attributes_present = true;
        document.attributes = flags;
    }
    else if (tag == FVM_SWF_TAG_DO_ABC || tag == FVM_SWF_TAG_DO_ABC_DEFINE)
    {
        if (version < FVM_SWF_ABC_MIN_VERSION || !(document.attributes & FVM_SWF_FILE_ATTRIBUTES_AS3))
        {
            return FVM_INVALID_ARGUMENT;
        }
        bool lazy = false;
        if (tag == FVM_SWF_TAG_DO_ABC)
        {
            if (size < 5 || (p[0] & ~1U) || p[1] || p[2] || p[3])
            {
                return FVM_INVALID_ARGUMENT;
            }
            const unsigned char *terminator = static_cast<const unsigned char *>(std::memchr(p + 4, 0, size - 4));
            if (!terminator || !fvm_swf_metadata_utf8(p + 4, (size_t)(terminator - p - 4)))
            {
                return FVM_INVALID_ARGUMENT;
            }
            lazy = p[0] != 0;
            size -= (size_t)(terminator + 1 - p);
            p = terminator + 1;
        }
        FVM_ABCLayout layout;
        const FVM_Result result = fvm_abc_read(p, size, layout);
        if (result == FVM_OK && abc)
        {
            abc->data = p;
            abc->size = size;
            abc->lazy = lazy;
            abc->layout = layout;
        }
        return result;
    }
    else if (tag == FVM_SWF_TAG_SYMBOL_CLASS)
    {
        if (version < FVM_SWF_ABC_MIN_VERSION || !(document.attributes & FVM_SWF_FILE_ATTRIBUTES_AS3))
        {
            return FVM_INVALID_ARGUMENT;
        }
        return fvm_swf_symbol_classes(p, size, document);
    }
    else if (tag == FVM_SWF_TAG_DEFINE_SCENE_AND_FRAME_LABEL_DATA)
    {
        if (version < FVM_SWF_VERSION_9 || !frames || document.scene_labels)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = fvm_swf_check_scene_labels(p, size, frames);
        if (result != FVM_OK)
        {
            return result;
        }
        document.scene_labels = p;
        document.scene_label_size = size;
    }
    else if (tag == FVM_SWF_TAG_METADATA)
    {
        if (!document.attributes_present || !(document.attributes & FVM_SWF_FILE_ATTRIBUTES_METADATA) ||
            document.metadata_present || !size || std::memchr(p, 0, size) != p + size - 1 ||
            !fvm_swf_metadata_utf8(p, size - 1))
        {
            return FVM_INVALID_ARGUMENT;
        }
        document.metadata_present = true;
        document.metadata = (const char *)p;
        document.metadata_size = size - 1;
    }
    else if (tag == FVM_SWF_TAG_PRODUCT_INFO && size != FVM_SWF_PRODUCT_INFO_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    else if (tag == FVM_SWF_TAG_PROTECT)
    {
        if (version < FVM_SWF_VERSION_2 ||
            (size && (version < FVM_SWF_VERSION_5 || std::memchr(p, 0, size) != p + size - 1)))
        {
            return FVM_INVALID_ARGUMENT;
        }
        document.protected_movie = true;
    }
    else if (tag == FVM_SWF_TAG_SCRIPT_LIMITS)
    {
        if (version < FVM_SWF_VERSION_7 || size != FVM_SWF_SCRIPT_LIMITS_BYTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned int recursion = p[0] | ((unsigned int)p[1] << 8);
        if (!recursion)
        {
            return FVM_INVALID_ARGUMENT;
        }
        document.script_limits_present = true;
        document.recursion_limit = recursion;
        document.script_timeout = p[2] | ((unsigned int)p[3] << 8);
    }
    else if (tag == FVM_SWF_TAG_ENABLE_DEBUGGER || tag == FVM_SWF_TAG_ENABLE_DEBUGGER2)
    {
        size_t prefix = tag == FVM_SWF_TAG_ENABLE_DEBUGGER2 ? FVM_SWF_DEBUGGER2_PREFIX_BYTES : 0;
        if (size <= prefix || std::memchr(p + prefix, 0, size - prefix) != p + size - 1)
        {
            return FVM_INVALID_ARGUMENT;
        }
        document.debugger_tag = tag;
        document.debugger_password = (const char *)(p + prefix);
        document.debugger_password_size = size - prefix - 1;
    }
    else if (tag == FVM_SWF_TAG_DEBUG_ID)
    {
        if (size != FVM_SWF_DEBUG_ID_BYTES)
        {
            return FVM_INVALID_ARGUMENT;
        }
        document.debug_id = p;
    }
    return FVM_OK;
}


/* Require the declared metadata tag before successful completion of the root stream. */
inline FVM_Result fvm_swf_document_finish(const FVM_SWFDocument &document, bool avm2 = false)
{
    if (((document.attributes & FVM_SWF_FILE_ATTRIBUTES_METADATA) != 0) != document.metadata_present)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return !avm2 && (document.attributes & FVM_SWF_FILE_ATTRIBUTES_AS3) ? FVM_UNSUPPORTED : FVM_OK;
}
#endif
