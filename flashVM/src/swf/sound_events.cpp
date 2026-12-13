/* Copyright (c) 2026 bhgv
 * EN: Inspect StartSound/SOUNDINFO from the root and authored sprites.
 * RU: Просмотр StartSound/SOUNDINFO на корневой шкале и в авторских спрайтах.
 */
#include "sound_source.hpp"
#include "../core/runtime.hpp"
#include "../core/execution_work_scope.hpp"
#include "reader.hpp"
#include "format_constants.h"
#include "sound_constants.h"
#include "sound_event_constants.h"
#include "sound_event_index.hpp"
#include <new>
#include <climits>
#include <cstring>

namespace
{


/* Parse one exact StartSound body and retain the envelope span only for this call. */
FVM_Result event_body(FVM_SWFReader &reader,
                      const unsigned char *bytes,
                      unsigned int frame,
                      FVM_SWFSoundEvent &event,
                      const unsigned char *&envelope,
                      FVM_ExecutionWorkScope &work, bool optional)
{
    FVM_Result charged = work.step();
    if (charged != FVM_OK)
    {
        return charged;
    }
    std::memset(&event, 0, sizeof(event));
    event.struct_size = sizeof(event);
    event.frame = frame;
    event.sound_id = (unsigned int)reader.integer(FVM_SWF_SOUND_UI16_BYTES);
    if (!event.sound_id)
    {
        envelope = 0;
        return optional && reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    event.flags = (unsigned int)reader.integer(1);
    if (event.flags & FVM_SWF_SOUND_EVENT_RESERVED)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (event.flags & FVM_SWF_SOUND_EVENT_IN_POINT)
    {
        event.in_point = reader.integer(FVM_SWF_SOUND_UI32_BYTES);
    }
    if (event.flags & FVM_SWF_SOUND_EVENT_OUT_POINT)
    {
        event.out_point = reader.integer(FVM_SWF_SOUND_UI32_BYTES);
    }
    if (event.flags & FVM_SWF_SOUND_EVENT_LOOPS)
    {
        event.loop_count = (unsigned int)reader.integer(FVM_SWF_SOUND_UI16_BYTES);
    }
    if (event.flags & FVM_SWF_SOUND_EVENT_ENVELOPE)
    {
        event.envelope_count = (unsigned int)reader.integer(1);
    }
    envelope = bytes + reader.position();
    for (unsigned int i = 0; i < event.envelope_count; ++i)
    {
        charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        reader.integer(FVM_SWF_SOUND_UI32_BYTES);
        unsigned long left = reader.integer(FVM_SWF_SOUND_UI16_BYTES);
        unsigned long right = reader.integer(FVM_SWF_SOUND_UI16_BYTES);
        if (left > FVM_SWF_SOUND_ENVELOPE_LEVEL_MAX || right > FVM_SWF_SOUND_ENVELOPE_LEVEL_MAX)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    return reader.good() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN: Collect selected event, envelope or frame ordinals during a canonical scan.
 * RU: Собрать выбранное событие, огибающую или номера событий кадра при разборе. */
struct EventScan
{
    size_t ordinal;                           /* Queried global event ordinal. */
    unsigned int selected_frame;              /* One-based frame to collect. */
    unsigned int sprite;                      /* Definition ID of the frame owner, or zero. */
    unsigned int button;                      /* Optional button identity for slot verification. */
    unsigned int slot;                        /* Slot checked when button is nonzero. */
    fvm_detail::vector<size_t> *frame_ordinals; /* Optional borrowed destination. */
    size_t count;                             /* Number of canonical events scanned so far. */
    bool found;                               /* Selected ordinal satisfies the query. */
    FVM_SWFSoundEvent event;                   /* Copy of the selected event. */
    const unsigned char *envelope;            /* Selected envelope, borrowed for the query. */
};


/* EN: Walk one bounded control stream and its sprite definitions. Nested streams
 * inherit avm2 from the root FileAttributes.
 * RU: Разобрать ограниченный поток команд и его спрайты. Вложенные потоки
 * наследуют avm2 из корневого FileAttributes. */
FVM_Result scan_events(const unsigned char *bytes, size_t size, unsigned int id, unsigned int total,
    unsigned int version, EventScan &scan, FVM_ExecutionWorkScope &work, bool avm2 = false)
{
    size_t at = 0;
    unsigned int frame = 1;
    bool saw_event = false;
    while (at < size)
    {
        const FVM_Result charged = work.step();
        if (charged != FVM_OK)
        {
            return charged;
        }
        FVM_SWFReader reader(bytes + at, size - at);
        const unsigned int header = (unsigned int)reader.integer(FVM_SWF_SOUND_UI16_BYTES);
        const unsigned int tag = header >> FVM_SWF_TAG_CODE_SHIFT;
        unsigned long length = header & FVM_SWF_TAG_LENGTH_MASK;
        if (length == FVM_SWF_TAG_LENGTH_MASK)
        {
            length = reader.integer(FVM_SWF_SOUND_UI32_BYTES);
        }
        if (!reader.good() || length > size - at - reader.position())
        {
            return FVM_INVALID_ARGUMENT;
        }
        at += reader.position();
        if (tag == FVM_SWF_TAG_END)
        {
            if (length || (frame - 1 != total && (!id || frame != 1 || saw_event)))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (!id && at != size)
            {
                return FVM_INVALID_ARGUMENT;
            }
            for (; at < size; ++at)
            {
                if (bytes[at])
                {
                    return FVM_INVALID_ARGUMENT;
                }
            }
            return FVM_OK;
        }
        if (tag == FVM_SWF_TAG_FILE_ATTRIBUTES && !id && version >= FVM_SWF_VERSION_9 &&
            length == FVM_SWF_SOUND_UI32_BYTES)
        {
            avm2 = (bytes[at] & FVM_SWF_FILE_ATTRIBUTES_AS3) != 0;
        }
        else if (tag == FVM_SWF_SOUND_EVENT_TAG)
        {
            if (frame > total)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_SWFSoundEvent current;
            const unsigned char *points = 0;
            FVM_SWFReader body(bytes + at, (size_t)length);
            FVM_Result result = event_body(body, bytes + at, frame, current, points, work, false);
            if (result != FVM_OK || !body.finished())
            {
                return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
            }
            if (scan.count == scan.ordinal && !scan.button)
            {
                scan.event = current;
                scan.envelope = points;
                scan.found = true;
            }
            if (scan.frame_ordinals && id == scan.sprite && frame == scan.selected_frame)
            {
                if (scan.frame_ordinals->size() >= FVM_SWF_SOUND_MAX_FRAME_ORDINALS)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                result = work.step();
                if (result != FVM_OK)
                {
                    return result;
                }
                scan.frame_ordinals->push_back(scan.count);
            }
            ++scan.count;
            saw_event = true;
        }
        else if (tag == FVM_SWF_DEFINE_BUTTON_SOUND)
        {
            if (id || version < FVM_SWF_VERSION_2)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_SWFButtonSoundEvents record;
            const FVM_Result result = fvm_swf_button_sound_events(bytes + at, (size_t)length, record, work);
            if (result != FVM_OK)
            {
                return result;
            }
            for (unsigned int i = 0; i < FVM_SWF_BUTTON_SOUND_SLOTS; ++i)
            {
                if (!record.events[i].sound_id)
                {
                    continue;
                }
                if (scan.count == scan.ordinal && (!scan.button || (record.id == scan.button && i == scan.slot)))
                {
                    scan.event = record.events[i];
                    scan.envelope = record.envelopes[i];
                    scan.found = true;
                }
                ++scan.count;
            }
        }
        else if (tag == FVM_SWF_TAG_DEFINE_SPRITE)
        {
            FVM_SWFReader body(bytes + at, (size_t)length);
            const unsigned int child = (unsigned int)body.integer(FVM_SWF_SOUND_UI16_BYTES);
            const unsigned int child_frames = (unsigned int)body.integer(FVM_SWF_SOUND_UI16_BYTES);
            if (id || !child || !body.good())
            {
                return FVM_INVALID_ARGUMENT;
            }
            /* EN: An empty class symbol contributes no control stream or sound events.
             * RU: Пустой символ класса не содержит команд и звуковых событий. */
            if (!avm2 || child_frames || length != body.position())
            {
                const FVM_Result result = scan_events(bytes + at + body.position(),
                    length - body.position(), child, child_frames, version, scan, work, avm2);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
        }
        else if (tag == FVM_SWF_TAG_SHOW_FRAME)
        {
            if (length || frame > total)
            {
                return FVM_INVALID_ARGUMENT;
            }
            ++frame;
        }
        at += (size_t)length;
    }
    return FVM_INVALID_ARGUMENT;
}


/* EN: Resolve an event or frame against the loaded canonical source, before publishing any result.
 * RU: Найти событие или кадр в загруженном исходном SWF до публикации результата. */
FVM_Result event_lookup(FVM_Context *context, size_t ordinal, FVM_SWFSoundEvent *out,
    const unsigned char **envelope, size_t *count, unsigned int selected_frame = 0,
    fvm_detail::vector<size_t> *frame_ordinals = 0, unsigned int button = 0, unsigned int slot = 0,
    unsigned int sprite = 0)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_swf_sound_source_info(context).declared_length || CHAR_BIT != FVM_SWF_SOUND_BYTE_BITS)
    {
        return FVM_UNSUPPORTED;
    }

    const fvm_detail::vector<unsigned char> &bytes = fvm_swf_sound_source_bytes(context);
    if (bytes.size() < FVM_SWF_SOUND_MIN_FILE_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t rectangle =
        (FVM_SWF_SOUND_RECT_WIDTH_BITS +
         FVM_SWF_SOUND_RECT_COORDINATES * (bytes[FVM_SWF_SOUND_FILE_PREFIX_BYTES] >> FVM_SWF_SOUND_RECT_WIDTH_SHIFT) +
         FVM_SWF_SOUND_BYTE_ROUNDING) /
        FVM_SWF_SOUND_BYTE_BITS;
    if (rectangle > bytes.size() - FVM_SWF_SOUND_FILE_PREFIX_BYTES ||
        bytes.size() - FVM_SWF_SOUND_FILE_PREFIX_BYTES - rectangle < FVM_SWF_SOUND_MOVIE_HEADER_BYTES)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t at = FVM_SWF_SOUND_FILE_PREFIX_BYTES + rectangle + FVM_SWF_SOUND_MOVIE_HEADER_BYTES;
    const FVM_SWFSoundEvent empty = {};
    EventScan scan = {ordinal, selected_frame, sprite, button, slot, frame_ordinals, 0, false, empty, 0};
    FVM_ExecutionWorkScope work(context);
    const FVM_Result result = scan_events(bytes.begin() + at, bytes.size() - at, 0, fvm_swf_sound_source_info(context).frame_count,
        fvm_swf_sound_source_info(context).version, scan, work);
    if (result != FVM_OK)
    {
        return result;
    }
    if (out)
    {
        if (!scan.found)
        {
            return FVM_NOT_FOUND;
        }
        FVM_SWFSoundInfo info;
        info.struct_size = sizeof(info);
        const FVM_Result resolved = fvm_swf_sound_info(context, scan.event.sound_id, &info);
        if (resolved != FVM_OK)
        {
            return resolved;
        }
        *out = scan.event;
        if (envelope)
        {
            *envelope = scan.envelope;
        }
    }
    if (count)
    {
        *count = scan.count;
    }
    return FVM_OK;
}
} // namespace


/* EN/RU: See sound_event_index.hpp. / См. sound_event_index.hpp. */
FVM_Result fvm_swf_button_sound_events(const unsigned char *bytes, size_t size,
    FVM_SWFButtonSoundEvents &out, FVM_ExecutionWorkScope &work)
{
    FVM_SWFReader reader(bytes, size);
    out.id = (unsigned int)reader.integer(FVM_SWF_SOUND_UI16_BYTES);
    if (!out.id)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < FVM_SWF_BUTTON_SOUND_SLOTS; ++i)
    {
        const FVM_Result result = event_body(reader, bytes, 0, out.events[i], out.envelopes[i], work, true);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return reader.finished() ? FVM_OK : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See sound_event_index.hpp. / См. sound_event_index.hpp. */
FVM_Result fvm_swf_check_button_sound(FVM_Context *context, size_t ordinal, unsigned int button, unsigned int slot)
{
    FVM_SWFSoundEvent event;
    return event_lookup(context, ordinal, &event, 0, 0, 0, 0, button, slot);
}


/* EN: Count valid canonical controls into out without resolving every sound ID.
 * RU: Сосчитать корректные команды в out без разрешения всех идентификаторов звуков. */
extern "C" FVM_Result fvm_swf_sound_event_count(FVM_Context *context, size_t *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t count = 0;
    FVM_Result result = event_lookup(context, 0, 0, 0, &count);
    if (result == FVM_OK)
    {
        *out = count;
    }
    return result;
}


/* EN: Copy the event at ordinal after validating the control streams and sound resource.
 * RU: Скопировать событие ordinal после проверки потоков команд и звукового ресурса. */
extern "C" FVM_Result fvm_swf_sound_event_at(FVM_Context *context, size_t ordinal, FVM_SWFSoundEvent *out)
{
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return event_lookup(context, ordinal, out, 0, 0);
}


/* Re-query the current file so no borrowed envelope address is part of the public ABI. */
extern "C" FVM_Result
fvm_swf_sound_event_envelope(FVM_Context *context, size_t ordinal, size_t point, FVM_SWFSoundEnvelope *out)
{
    if (!out || out->struct_size != sizeof(*out))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFSoundEvent event;
    const unsigned char *bytes = 0;
    FVM_Result result = event_lookup(context, ordinal, &event, &bytes, 0);
    if (result != FVM_OK)
    {
        return result;
    }
    if (point >= event.envelope_count)
    {
        return FVM_NOT_FOUND;
    }


    FVM_SWFReader reader(bytes + point * FVM_SWF_SOUND_ENVELOPE_BYTES, FVM_SWF_SOUND_ENVELOPE_BYTES);
    FVM_SWFSoundEnvelope value;
    value.struct_size = sizeof(value);
    value.position_44 = reader.integer(FVM_SWF_SOUND_UI32_BYTES);
    value.left_level = (unsigned int)reader.integer(FVM_SWF_SOUND_UI16_BYTES);
    value.right_level = (unsigned int)reader.integer(FVM_SWF_SOUND_UI16_BYTES);
    *out = value;
    return FVM_OK;
}


/* Build one canonical frame index transactionally; parsing and collection share native work. */
FVM_Result fvm_swf_sound_frame_ordinals(FVM_Context *context, unsigned int frame, unsigned int sprite,
    fvm_detail::vector<size_t> &out)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing || !frame)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!fvm_swf_sound_source_info(context).declared_length)
    {
        return FVM_UNSUPPORTED;
    }
    if (!sprite && frame > fvm_swf_sound_source_info(context).frame_count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::vector<size_t> pending;
        FVM_Result result = event_lookup(context, 0, 0, 0, 0, frame, &pending, 0, 0, sprite);
        if (result == FVM_OK)
        {
            out.swap(pending);
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
