/* Copyright (c) 2026 bhgv
 * EN: Read EncodedU32 scene and label offsets and own their names in the imported timeline.
 * RU: Читать смещения сцен и меток EncodedU32 и хранить их имена в шкале импортированного фильма.
 */
#include "scene_labels.hpp"
#include "document.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"
#include <algorithm>

namespace
{
using namespace fvm_movieclip_storage;

const unsigned int PayloadBits = 7; /* Width of each EncodedU32 data group. */
const unsigned int PayloadMask = 0x7f; /* Low bits of an EncodedU32 group. */
const unsigned int LastGroupMask = 0x0f; /* Only four bits remain in the fifth group. */
const unsigned int LastShift = 28; /* Start of the final EncodedU32 data group. */


/* EN: Borrow one name range in a checked tag and preserve wire order among ties.
 * RU: Заимствовать имя из проверенного тега и сохранить порядок при равных смещениях. */
struct NamedFrame
{
    unsigned long offset;       /* Zero-based frame in the root timeline. */
    const unsigned char *bytes; /* UTF-8 name borrowed from the tag. */
    size_t size;                /* Length excluding the terminator. */
    size_t ordinal;             /* Entry index before sorting. */
};

typedef fvm_detail::vector<NamedFrame> NamedFrames; /* Optional staging for one tag list. */


/* EN: Order by frame and preserve the original order of entries at the same frame.
 * RU: Упорядочить по кадру, оставив исходный порядок при совпадении позиции. */
bool frame_before(const NamedFrame &a, const NamedFrame &b)
{
    return a.offset == b.offset ? a.ordinal < b.ordinal : a.offset < b.offset;
}


/* EN: Consume at most five bytes, rejecting truncation and bits outside the word.
 * RU: Прочитать до пяти байтов, отклоняя обрыв и биты за пределом слова. */
bool encoded_u32(const unsigned char *&cursor, const unsigned char *end, unsigned long &out)
{
    out = 0;
    for (unsigned int shift = 0; cursor != end; shift += PayloadBits)
    {
        const unsigned int group = *cursor++;
        if (shift == LastShift && group > LastGroupMask)
        {
            return false;
        }
        out |= static_cast<unsigned long>(group & PayloadMask) << shift;
        if (group <= PayloadMask)
        {
            return true;
        }
    }
    return false;
}


/* EN: Read one counted list of terminated names. With no staging vector, validate in place.
 * RU: Прочитать список строк с терминатором. Без вектора только проверить разметку. */
FVM_Result named_frames(const unsigned char *&cursor, const unsigned char *end, unsigned int total,
                        NamedFrames *entries, size_t *remaining)
{
    unsigned long count;
    if (!encoded_u32(cursor, end, count) || count > static_cast<size_t>(end - cursor) / 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (entries)
    {
        if (remaining && count > *remaining / sizeof(NamedFrame))
        {
            return FVM_OUT_OF_MEMORY;
        }
        if (remaining)
        {
            *remaining -= count * sizeof(NamedFrame);
        }
        entries->reserve(count);
    }
    for (unsigned long i = 0; i < count; ++i)
    {
        NamedFrame entry;
        if (!encoded_u32(cursor, end, entry.offset) || entry.offset >= total)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned char *zero = static_cast<const unsigned char *>(std::memchr(cursor, 0, end - cursor));
        if (!zero || !fvm_swf_metadata_utf8(cursor, zero - cursor))
        {
            return FVM_INVALID_ARGUMENT;
        }
        entry.bytes = cursor;
        entry.size = zero - cursor;
        entry.ordinal = i;
        if (entries)
        {
            entries->push_back(entry);
        }
        cursor = zero + 1;
    }
    return FVM_OK;
}


/* [GC:] EN: Publish an ordered name list under the caller's import barrier.
 * RU: Записать упорядоченный список имён под барьером импорта вызывающей стороны. */
FVM_Result store_names(FVM_Object &frames, const char *key, NamedFrames &entries)
{
    if (entries.empty())
    {
        return FVM_OK;
    }
    std::sort(entries.begin(), entries.end(), frame_before);
    FVM_Context *context = frames.owner;
    FVM_Object *table = 0;
    FVM_Result result = fvm_object_create(context, &table);
    if (result != FVM_OK)
    {
        return result;
    }
    frames.properties[key] = object(table);
    for (size_t i = 0; i < entries.size(); ++i)
    {
        FVM_Object *entry = 0;
        result = fvm_object_create(context, &entry);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Value name;
        result = fvm_native_result(context, fvm_value_string_bytes(&name,
            reinterpret_cast<const char *>(entries[i].bytes), entries[i].size), &name);
        if (result != FVM_OK)
        {
            return result;
        }
        entry->indexed[FVM_SWF_NAMED_FRAME_SLOT] = number(entries[i].offset + 1);
        entry->indexed[FVM_SWF_FRAME_NAME_SLOT] = name;
        table->indexed[static_cast<unsigned long>(i)] = object(entry);
    }
    return FVM_OK;
}
}


/* EN/RU: See scene_labels.hpp. / См. scene_labels.hpp. */
FVM_Result fvm_swf_check_scene_labels(const unsigned char *data, size_t size, unsigned int total)
{
    const unsigned char *end = data + size;
    FVM_Result result = named_frames(data, end, total, 0, 0);
    if (result == FVM_OK)
    {
        result = named_frames(data, end, total, 0, 0);
    }
    return result == FVM_OK && data != end ? FVM_INVALID_ARGUMENT : result;
}


/* [GC:] EN/RU: See scene_labels.hpp. / См. scene_labels.hpp. */
FVM_Result fvm_swf_store_scene_labels(FVM_Object &frames, const unsigned char *data, size_t size,
                                     unsigned int total, size_t *remaining)
{
    const unsigned char *end = data + size;
    NamedFrames scenes, labels;
    FVM_Result result = named_frames(data, end, total, &scenes, remaining);
    if (result == FVM_OK)
    {
        result = named_frames(data, end, total, &labels, remaining);
    }
    if (result != FVM_OK || data != end)
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    result = store_names(frames, FVM_SWF_SCENE_TABLE, scenes);
    return result == FVM_OK ? store_names(frames, FVM_SWF_LABEL_TABLE, labels) : result;
}
