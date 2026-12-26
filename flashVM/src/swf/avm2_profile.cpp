/* Copyright (c) 2026 bhgv
 * EN: Admit SWF 9 display controls without allowing embedded AVM1 actions.
 * RU: Допускать действия сцены SWF 9, исключая вложенный код AVM1.
 */
#include "avm2_profile.hpp"
#include "button.hpp"
#include "document.hpp"
#include "clip_action_constants.h"
#include "import_assets.hpp"
#include "morph.hpp"
#include "reader.hpp"
#include "sound_event_constants.h"
#include "sound_stream_constants.h"
#include "text_tags.h"
#include "video.hpp"

namespace
{


/* EN: Read a little-endian tag or character field whose extent was checked by the caller.
 * RU: Прочитать поле тега или символа в порядке little-endian после проверки границ. */
unsigned long little(const unsigned char *bytes, size_t count)
{
    unsigned long value = 0;
    for (size_t i = 0; i < count; ++i)
    {
        value |= static_cast<unsigned long>(bytes[i]) << (8 * i);
    }
    return value;
}


/* EN: Admit display-list controls without clip-action records, including nested placement.
 * RU: Допустить действия списка сцены без ClipActions, включая вложенные размещения. */
bool display_control(unsigned int tag, const unsigned char *bytes, size_t size)
{
    switch (tag)
    {
    case FVM_SWF_TAG_SHOW_FRAME:
    case FVM_SWF_TAG_FRAME_LABEL:
    case FVM_SWF_TAG_PLACE_OBJECT:
    case FVM_SWF_TAG_REMOVE_OBJECT:
    case FVM_SWF_TAG_REMOVE_OBJECT2:
    case FVM_SWF_SOUND_EVENT_TAG:
    case FVM_SWF_SOUND_STREAM_HEAD:
    case FVM_SWF_SOUND_STREAM_HEAD2:
    case FVM_SWF_SOUND_STREAM_BLOCK:
    case FVM_SWF_VIDEO_FRAME:
    case FVM_SWF_TAG_SET_TAB_INDEX:
        return true;
    case FVM_SWF_TAG_PLACE_OBJECT2:
    case FVM_SWF_TAG_PLACE_OBJECT3:
        return size && !(bytes[0] & FVM_SWF_PLACE_HAS_CLIP_ACTIONS);
    default:
        return false;
    }
}


/* EN: Validate the bounded control stream inside DefineSprite, retaining its original frame count.
 * RU: Проверить ограниченный поток действий DefineSprite с исходным числом кадров. */
FVM_Result sprite(const unsigned char *data, size_t size)
{
    /* EN: A class-only sprite can consist of its zero-frame header.
     * RU: Спрайт для привязки класса может состоять из заголовка с нулём кадров. */
    if (size == 4 && !little(data + 2, 2))
    {
        return FVM_OK;
    }
    if (size < 6)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t cursor = 4; /* Sprite ID and frame count precede the nested stream. */
    unsigned int frames = 0;
    while (size - cursor >= 2)
    {
        const unsigned long header = little(data + cursor, 2);
        cursor += 2;
        const unsigned int tag = header >> FVM_SWF_TAG_CODE_SHIFT;
        unsigned long bytes = header & FVM_SWF_TAG_LENGTH_MASK;
        if (bytes == FVM_SWF_TAG_LENGTH_MASK)
        {
            if (size - cursor < 4)
            {
                return FVM_INVALID_ARGUMENT;
            }
            bytes = little(data + cursor, 4);
            cursor += 4;
        }
        if (bytes > size - cursor)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (tag == FVM_SWF_TAG_END)
        {
            if (bytes || (frames && frames != little(data + 2, 2)))
            {
                return FVM_INVALID_ARGUMENT;
            }
            for (; cursor < size; ++cursor)
            {
                if (data[cursor])
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            return FVM_OK;
        }
        if (!display_control(tag, data + cursor, bytes))
        {
            return FVM_UNSUPPORTED;
        }
        if (tag == FVM_SWF_TAG_SHOW_FRAME)
        {
            if (bytes || ++frames > little(data + 2, 2))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        cursor += bytes;
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN: Record a supported definition ID for subsequent SymbolClass resolution.
 * RU: Сохранить ID поддерживаемого определения для последующего SymbolClass. */
FVM_Result record_character(FVM_SWFAVM2Profile &profile, unsigned int tag, unsigned long id, size_t &limit)
{
    if ((!id && tag != FVM_SWF_DEFINE_VIDEO) || profile.characters.find(id) != profile.characters.end())
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t cost = sizeof(fvm_detail::map<unsigned long, unsigned int>::entry);
    if (limit < cost)
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= cost;
    profile.characters[id] = tag;
    return FVM_OK;
}


/* EN: Register the ID of a native definition and verify sprite controls before using it.
 * RU: Зарегистрировать ID определения и проверить команды спрайта перед использованием. */
FVM_Result define(FVM_SWFAVM2Profile &profile, unsigned int tag, const unsigned char *bytes, size_t size, size_t &limit)
{
    if (size < 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = record_character(profile, tag, little(bytes, 2), limit);
    return result == FVM_OK && tag == FVM_SWF_TAG_DEFINE_SPRITE ? sprite(bytes, size) : result;
}


/* EN: Reserve imported IDs within the plan budget. Their resolved kinds are checked by the importer.
 * RU: Зарезервировать ID импорта в бюджете плана. Фактические типы проверяет импортёр. */
FVM_Result import_ids(FVM_SWFAVM2Profile &profile, const unsigned char *bytes, size_t size, size_t &limit)
{
    FVM_SWFReader reader(bytes, size);
    const char *text = 0;
    size_t length = 0;
    unsigned int count = 0;
    if (!fvm_swf::read_import_header(reader, true, text, length, count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        unsigned int id = 0;
        if (!fvm_swf::read_import_name(reader, id, text, length))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Result result = record_character(profile, FVM_SWF_TAG_IMPORT_ASSETS2, id, limit);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return reader.finished() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Borrow validated class names and keep the tag position for ordering checks.
 * RU: Заимствовать проверенные имена классов и сохранить позицию тега для проверки порядка. */
FVM_Result bindings(FVM_SWFAVM2Profile &profile, const unsigned char *bytes, size_t size,
                    unsigned int frame, size_t blocks, size_t &limit)
{
    const unsigned long count = little(bytes, 2); /* The document reader validated the tag. */
    if (count > limit / sizeof(FVM_AVM2SymbolSource))
    {
        return FVM_OUT_OF_MEMORY;
    }
    limit -= count * sizeof(FVM_AVM2SymbolSource);
    size_t cursor = 2;
    for (unsigned long i = 0; i < count; ++i)
    {
        FVM_SWFSymbolClass binding;
        const FVM_Result result = fvm_swf_next_symbol_class(bytes, size, cursor, binding);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_AVM2SymbolKind kind = FVM_AVM2_SPRITE_SYMBOL;
        if (binding.id)
        {
            const fvm_detail::map<unsigned long, unsigned int>::const_iterator match = profile.characters.find(binding.id);
            if (match == profile.characters.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            switch (match->second)
            {
            case FVM_SWF_DEFINE_BUTTON:
            case FVM_SWF_DEFINE_BUTTON2:
                kind = FVM_AVM2_BUTTON_SYMBOL;
                break;
            case FVM_SWF_TAG_DEFINE_FONT2:
            case FVM_SWF_TAG_DEFINE_FONT3:
            case FVM_SWF_TAG_DEFINE_FONT4:
                kind = FVM_AVM2_FONT_SYMBOL;
                break;
            case FVM_SWF_TAG_DEFINE_SPRITE:
                break;
            case FVM_SWF_TAG_IMPORT_ASSETS2:
                kind = FVM_AVM2_IMPORTED_SYMBOL;
                break;
            default:
                return FVM_UNSUPPORTED;
            }
        }
        const FVM_AVM2SymbolSource source = {binding.id, binding.name, frame, blocks, kind};
        profile.symbols.push_back(source);
    }
    return FVM_OK;
}
}


/* EN/RU: See avm2_profile.hpp. / См. avm2_profile.hpp. */
FVM_Result FVM_SWFAVM2Profile::accept(unsigned int tag, const unsigned char *data, size_t size,
                                      unsigned int frame, size_t blocks, size_t &limit)
{
    switch (tag)
    {
    case FVM_SWF_TAG_END:
    case FVM_SWF_TAG_FILE_ATTRIBUTES:
    case FVM_SWF_TAG_DO_ABC:
    case FVM_SWF_TAG_DO_ABC_DEFINE:
    case FVM_SWF_TAG_PRODUCT_INFO:
    case FVM_SWF_TAG_SET_BACKGROUND_COLOR:
    case FVM_SWF_TAG_SCRIPT_LIMITS:
    case FVM_SWF_TAG_METADATA:
    case FVM_SWF_TAG_DEBUG_ID:
    case FVM_SWF_TAG_ENABLE_DEBUGGER2:
    case FVM_SWF_TAG_PROTECT:
        return FVM_OK;
    case FVM_SWF_TAG_SYMBOL_CLASS:
        return bindings(*this, data, size, frame, blocks, limit);
    case FVM_SWF_TAG_DEFINE_SCENE_AND_FRAME_LABEL_DATA:
        return FVM_OK; /* The root document reader checked the complete tag. */
    case FVM_SWF_TAG_EXPORT_ASSETS:
        return FVM_OK; /* The native importer checks linkage and resolves AVM2 imports as artwork. */
    case FVM_SWF_TAG_IMPORT_ASSETS2:
        return import_ids(*this, data, size, limit);
    case FVM_SWF_DEFINE_BUTTON_SOUND:
        return FVM_OK; /* The root sound importer validates the association and its events. */
    case FVM_SWF_DEFINE_BUTTON_CXFORM:
        return FVM_OK; /* The button importer checks the RGB transforms against the definition. */
    case FVM_SWF_TAG_JPEG_TABLES:
    case FVM_SWF_TAG_DEFINE_FONT_INFO:
    case FVM_SWF_TAG_DEFINE_FONT_INFO2:
    case FVM_SWF_TAG_DEFINE_FONT_ALIGN_ZONES:
    case FVM_SWF_TAG_DEFINE_FONT_NAME:
    case FVM_SWF_TAG_CSM_TEXT_SETTINGS:
    case FVM_SWF_SCALING_GRID:
        return FVM_OK; /* Metadata for resources validated by the native importer. */
    case FVM_SWF_DEFINE_BUTTON2:
        if (size < 6)
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (little(data + 3, 2))
        {
            return FVM_UNSUPPORTED; /* AS3 buttons have no conditional AVM1 actions. */
        }
        return define(*this, tag, data, size, limit);
    case FVM_SWF_DEFINE_BUTTON:
    {
        const FVM_Result status = fvm_swf_check_legacy_button(data, size);
        return status == FVM_OK ? define(*this, tag, data, size, limit) : status;
    }
    case FVM_SWF_TAG_DEFINE_SPRITE:
    case FVM_SWF_TAG_DEFINE_SHAPE:
    case FVM_SWF_TAG_DEFINE_SHAPE2:
    case FVM_SWF_TAG_DEFINE_SHAPE3:
    case FVM_SWF_TAG_DEFINE_SHAPE4:
    case FVM_SWF_TAG_DEFINE_BITS:
    case FVM_SWF_TAG_DEFINE_BITS_JPEG2:
    case FVM_SWF_TAG_DEFINE_BITS_JPEG3:
    case FVM_SWF_TAG_DEFINE_BITS_JPEG4:
    case FVM_SWF_TAG_DEFINE_BITS_LOSSLESS:
    case FVM_SWF_TAG_DEFINE_BITS_LOSSLESS2:
    case FVM_SWF_TAG_DEFINE_FONT:
    case FVM_SWF_TAG_DEFINE_FONT2:
    case FVM_SWF_TAG_DEFINE_FONT3:
    case FVM_SWF_TAG_DEFINE_FONT4:
    case FVM_SWF_TAG_DEFINE_TEXT:
    case FVM_SWF_TAG_DEFINE_TEXT2:
    case FVM_SWF_TAG_DEFINE_EDIT_TEXT:
    case FVM_SWF_TAG_DEFINE_MORPH:
    case FVM_SWF_TAG_DEFINE_MORPH2:
    case FVM_SWF_TAG_DEFINE_SOUND:
    case FVM_SWF_DEFINE_VIDEO:
        return define(*this, tag, data, size, limit);
    default:
        return display_control(tag, data, size) ? FVM_OK : FVM_UNSUPPORTED;
    }
}
