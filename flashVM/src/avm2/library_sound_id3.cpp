/* Copyright (c) 2026 bhgv
 * [GC:] EN: Decode the common ID3 fields of a completed MP3 request on its owner.
 * RU: Разобрать основные поля ID3 завершённого запроса MP3 в потоке владельца.
 */
#include "library_sound_id3.hpp"
#include "byte_array.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "slot_records.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/linked_sound_state.hpp"
#include "../standard/connection/connections.hpp"
#include "flashvm/utf8.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;
const char Owner[] = "$avm2Sound";       /* Private traced link from native Sound state. */
const char CallerOrigin[] = "$avm2SoundOrigin"; /* Counted original movie location at load. */
const char FinalLocation[] = "$avm2SoundLocation"; /* Canonical location confirmed by the data host. */
const char AccessDenied[] = "$avm2SoundAccessDenied"; /* A complete response has no metadata grant. */
const size_t HeaderBytes = 10U;         /* Fixed ID3v2 tag and frame headers for v2.3/v2.4. */
const size_t TrailerBytes = 128U;      /* Fixed ID3v1 record at EOF. */
const size_t MaxTextBytes = 4096U;      /* Bound one guest-facing string before decoding. */
const unsigned char SynchsafeMask = 0x7fU; /* Seven usable bits per ID3 size byte. */
const unsigned char TagUnsupportedFlags = 0xa0U; /* Global unsynchronisation and experimental formats. */
const unsigned char TagExtendedHeader = 0x40U; /* Extended header precedes the first frame. */
const unsigned int FirstSupportedVersion = 3U; /* ID3v2.3 with big-endian frame sizes. */
const unsigned int SyncFrameVersion = 4U; /* ID3v2.4 with synchsafe frame sizes. */
const unsigned short Bom = 0xfeffU;     /* UTF-16 byte order marker. */
const unsigned short ReversedBom = 0xfffeU; /* Marker read in the opposite order. */

enum Encoding
{
    Latin1,   /* One byte per ISO-8859-1 character. */
    Utf16Bom, /* UTF-16 with a mandatory byte order marker. */
    Utf16BE,  /* UTF-16 big-endian without a marker. */
    Utf8      /* UTF-8 encoded Unicode text. */
};

struct Field
{
    const char *id;       /* Canonical ID3v2 frame tag. */
    const char *name;     /* Public ID3Info slot. */
    size_t v1_offset;     /* Offset in the trailing ID3v1 record. */
    size_t v1_size;       /* Width of that field, or zero when absent. */
};

const Field Fields[] = {
    {"TIT2", "songName", 3, 30}, {"TPE1", "artist", 33, 30},
    {"TALB", "album", 63, 30}, {"TYER", "year", 93, 4},
    {"COMM", "comment", 97, 30}, {"TRCK", "track", 0, 0},
    {"TCON", "genre", 0, 0}
};


/* EN: Read a four-byte size. Synchsafe fields reject reserved high bits.
 * RU: Прочитать размер из четырёх байтов. Для synchsafe проверить старшие биты. */
bool read_size(const unsigned char *bytes, bool sync, size_t &size)
{
    size = 0;
    for (size_t i = 0; i < 4; ++i)
    {
        if (sync && bytes[i] > SynchsafeMask)
        {
            return false;
        }
        size = (size << (sync ? 7 : 8)) | bytes[i];
    }
    return true;
}


/* EN: Find the first text terminator in the given encoding.
 * RU: Найти первый ограничитель текста в указанной кодировке. */
size_t text_end(const unsigned char *bytes, size_t size, size_t width)
{
    size_t i = 0;
    for (; i + width <= size; i += width)
    {
        if (!bytes[i] && (width == 1 || !bytes[i + 1]))
        {
            break;
        }
    }
    return i;
}


/* [GC:] EN: Decode one bounded, validated text value and promote it to a managed string.
 * RU: Проверить и декодировать одно ограниченное текстовое значение в управляемую строку. */
FVM_Result text_value(FVM_Context *context, unsigned int encoding, const unsigned char *bytes, size_t size, FVM_Value &out)
{
    out = object(0);
    if (size > MaxTextBytes || encoding > Utf8)
    {
        return FVM_OK;
    }
    const bool wide = encoding == Utf16Bom || encoding == Utf16BE;
    bool little = false;
    if (encoding == Utf16Bom)
    {
        if (size < 2)
        {
            return FVM_OK;
        }
        const uint64_t marker = read_byte_word(bytes, 2, false);
        if (marker != Bom && marker != ReversedBom)
        {
            return FVM_OK;
        }
        little = marker != Bom;
        bytes += 2;
        size -= 2;
    }
    size = text_end(bytes, size, wide ? 2 : 1);
    if (!size)
    {
        return FVM_OK;
    }
    if (encoding == Utf8)
    {
        const char *raw = reinterpret_cast<const char *>(bytes);
        return fvm_utf8_validate(raw, size, 0) == FVM_UTF8_OK ?
            fvm_native_result(context, fvm_value_string_bytes(&out, raw, size), &out) : FVM_OK;
    }
    fvm_detail::vector<unsigned short> units(size / (wide ? 2 : 1));
    for (size_t i = 0; i < units.size(); ++i)
    {
        units[i] = wide ? static_cast<unsigned short>(read_byte_word(bytes + i * 2, 2, little)) : bytes[i];
    }
    return fvm_value_string_utf16(context, units.begin(), units.size(), &out);
}


/* [GC:] EN: Write the exact typed SlotRecord field when a frame supplies text.
 * RU: Записать типизированное поле SlotRecord, если кадр содержит текст. */
FVM_Result set_text(FVM_Value &record, const Field &field, unsigned int encoding,
                   const unsigned char *bytes, size_t size, bool &any)
{
    FVM_Value value, key;
    FVM_Context *context = record.object->owner;
    FVM_Result result = text_value(context, encoding, bytes, size, value);
    if (result == FVM_OK && value.type == FVM_VALUE_STRING)
    {
        fvm_value_string(&key, field.name);
        result = write_record(context, record, key, value);
        any = any || result == FVM_OK;
    }
    return result;
}


/* EN: Accept resolved local paths and HTTP(S) origins supplied by the host.
 * RU: Принимать разрешённые локальные пути и источники HTTP(S) от хоста. */
bool verified_location(const FVM_Value &value, const fvm_connections::Origin &origin)
{
    if (origin.remote)
    {
        return true;
    }
    if (value.type != FVM_VALUE_STRING)
    {
        return false;
    }
    const size_t size = fvm_value_string_size(&value);
    const char *path = value.string;
    if (!size || (size > 1 && (path[0] == '/' || path[0] == '\\') && (path[1] == '/' || path[1] == '\\')))
    {
        return false;
    }
    if (!std::memchr(path, ':', size))
    {
        return true;
    }
    return size > 2 && ((path[0] >= 'a' && path[0] <= 'z') || (path[0] >= 'A' && path[0] <= 'Z')) &&
        path[1] == ':' && (path[2] == '/' || path[2] == '\\');
}


/* [GC:] EN: Read plain text frames inside the declared ID3v2 tag boundary.
 * RU: Прочитать открытые текстовые кадры в границах объявленного тега ID3v2. */
FVM_Result read_v2(FVM_Value &record, const unsigned char *bytes, size_t size, bool &any)
{
    if (size < HeaderBytes || std::memcmp(bytes, "ID3", 3) ||
        bytes[3] < FirstSupportedVersion || bytes[3] > SyncFrameVersion || bytes[5] & TagUnsupportedFlags)
    {
        return FVM_OK;
    }
    const bool sync = bytes[3] == SyncFrameVersion;
    size_t body = 0, pos = HeaderBytes;
    if (!read_size(bytes + 6, true, body) || body > size - HeaderBytes)
    {
        return FVM_OK;
    }
    const size_t end = HeaderBytes + body;
    if (bytes[5] & TagExtendedHeader)
    {
        size_t extra = 0;
        if (body < 4 || !read_size(bytes + pos, sync, extra) || extra < 6U ||
            extra > body - (sync ? 0 : 4))
        {
            return FVM_OK;
        }
        pos += extra + (sync ? 0 : 4);
    }
    FVM_ExecutionWorkScope work(record.object->owner);
    while (end - pos >= HeaderBytes && bytes[pos])
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        const unsigned char *frame = bytes + pos;
        size_t length = 0;
        pos += HeaderBytes;
        if (!read_size(frame + 4, sync, length) || length > end - pos)
        {
            break;
        }
        if (length && !frame[9])
        {
            for (size_t i = 0; i < sizeof(Fields) / sizeof(*Fields); ++i)
            {
                const Field &field = Fields[i];
                const bool date = !std::strcmp(field.id, "TYER") && !std::memcmp(frame, "TDRC", 4);
                if (std::memcmp(frame, field.id, 4) && !date)
                {
                    continue;
                }
                const unsigned int encoding = bytes[pos];
                size_t skip = 1;
                if (!std::memcmp(frame, "COMM", 4))
                {
                    const size_t width = encoding == Utf16Bom || encoding == Utf16BE ? 2 : 1;
                    if (length < 4 + width)
                    {
                        break;
                    }
                    skip = 4 + text_end(bytes + pos + 4, length - 4, width) + width;
                }
                if (skip <= length)
                {
                    const FVM_Result result = set_text(record, field, encoding, bytes + pos + skip, length - skip, any);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                }
                break;
            }
        }
        pos += length;
    }
    return FVM_OK;
}


/* [GC:] EN: Read fixed ID3v1 fields when no supported leading frames supplied metadata.
 * RU: Прочитать фиксированные поля ID3v1 при отсутствии поддерживаемых начальных кадров. */
FVM_Result read_v1(FVM_Value &record, const unsigned char *tag, bool &any)
{
    const bool has_track = !tag[125] && tag[126];
    FVM_Result result = FVM_OK;
    for (size_t i = 0; result == FVM_OK && i < sizeof(Fields) / sizeof(*Fields); ++i)
    {
        const Field &field = Fields[i];
        if (field.v1_size)
        {
            size_t length = has_track && field.v1_offset == 97 ? 28 : field.v1_size;
            const unsigned char *start = tag + field.v1_offset;
            while (length && (start[length - 1] == ' ' || !start[length - 1]))
            {
                --length;
            }
            result = set_text(record, field, Latin1, start, length, any);
        }
        else if (has_track && !std::strcmp(field.id, "TRCK"))
        {
            const unsigned int track = tag[126];
            const unsigned char digits[] = {static_cast<unsigned char>('0' + track / 100),
                static_cast<unsigned char>('0' + (track / 10) % 10), static_cast<unsigned char>('0' + track % 10)};
            const size_t first = track >= 100 ? 0 : track >= 10 ? 1 : 2;
            result = set_text(record, field, Latin1, digits + first, sizeof(digits) - first, any);
        }
    }
    return result;
}
}


/* [GC:] EN/RU: See library_sound_id3.hpp. / См. library_sound_id3.hpp. */
void bind_sound_id3(FVM_Object &native, FVM_Object &sound)
{
    fvm_linked_sound::sound_state(&native)->properties[Owner] = object(&sound);
}


/* [GC:] EN/RU: See library_sound_id3.hpp. / См. library_sound_id3.hpp. */
FVM_Result reset_sound_id3(FVM_Object &native, FVM_Object *caller)
{
    FVM_Object &state = *fvm_linked_sound::sound_state(&native);
    const fvm_connections::Origin origin = fvm_connections::origin(native.owner, caller);
    FVM_Value source;
    const FVM_Result result = fvm_native_result(native.owner,
        fvm_value_string_bytes(&source, origin.source.c_str(), origin.source.size()), &source);
    if (result == FVM_OK)
    {
        state.properties[CallerOrigin] = source;
        state.properties.erase(FinalLocation);
        state.properties.erase(AccessDenied);
    }
    return result;
}


/* [GC:] EN/RU: See library_sound_id3.hpp. / См. library_sound_id3.hpp. */
FVM_Result set_sound_response_location(FVM_Object &native, const char *bytes, size_t size)
{
    FVM_Object *sound = 0;
    FVM_Object *state = fvm_linked_sound::sound_state(&native);
    if (!state || private_object(state, Owner, sound) != FVM_OK)
    {
        return FVM_OK;
    }
    FVM_Value location;
    const FVM_Result result = fvm_native_result(native.owner, fvm_value_string_bytes(&location, bytes, size), &location);
    if (result == FVM_OK)
    {
        state->properties[FinalLocation] = location;
    }
    return result;
}


/* [GC:] EN/RU: See library_sound_id3.hpp. / См. library_sound_id3.hpp. */
FVM_Result read_sound_id3(FVM_Object &native, const FVM_Value &value, FVM_Value &out)
{
    FVM_Value denied;
    if (field(fvm_linked_sound::sound_state(&native), AccessDenied, denied) == FVM_OK && denied.boolean)
    {
        return raise_error(native.owner, NativeSecurityError, "Sound metadata is outside the source sandbox", 2122);
    }
    out = value.type == FVM_VALUE_OBJECT ? value : object(0);
    return FVM_OK;
}


/* [GC:] EN/RU: See library_sound_id3.hpp. / См. library_sound_id3.hpp. */
FVM_Result prepare_sound_id3(FVM_Object &native, const void *input, size_t size)
{
    FVM_Object *sound = 0;
    FVM_Object *state = fvm_linked_sound::sound_state(&native);
    if (!state || private_object(state, Owner, sound) != FVM_OK)
    {
        return FVM_OK;
    }
    FVM_Value source = object(0), location = object(0);
    field(state, CallerOrigin, source);
    field(state, FinalLocation, location);
    const fvm_connections::Origin final_origin = fvm_connections::origin(location, 0);
    if (!verified_location(location, final_origin) ||
        !fvm_connections::same_origin(fvm_connections::origin(source, 0), final_origin))
    {
        fvm_value_boolean(&state->properties[AccessDenied], true);
        return FVM_OK;
    }
    const unsigned char *bytes = static_cast<const unsigned char *>(input);
    const bool leading = size >= HeaderBytes && !std::memcmp(bytes, "ID3", 3);
    const bool trailing = size >= TrailerBytes && !std::memcmp(bytes + size - TrailerBytes, "TAG", 3);
    if (!leading && !trailing)
    {
        return FVM_OK;
    }
    FVM_ObjectRootScope keep_sound(native.owner, sound);
    FVM_Value record;
    FVM_Result result = construct_record(native.owner, NativeID3Info, 0, 0, record);
    FVM_ObjectRootScope keep_record(native.owner, result == FVM_OK ? record.object : 0);
    bool any = false;
    if (result == FVM_OK && leading)
    {
        result = read_v2(record, bytes, size, any);
    }
    if (result == FVM_OK && !any && trailing)
    {
        result = read_v1(record, bytes + size - TrailerBytes, any);
    }
    if (result == FVM_OK && any)
    {
        sound->indexed[LibraryFifth] = record;
    }
    return result;
}
}
