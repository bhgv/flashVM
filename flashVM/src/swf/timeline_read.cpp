/* Copyright (c) 2026 bhgv
 * EN: Read bounded root and sprite timeline controls and dictionary resources.
 * RU: Разбор ограниченных команд шкал и ресурсов корня и спрайтов.
 */
#include "timeline.hpp"
#include "flashvm/swf_sound.h"
#include "sound_stream_constants.h"
#include "sound_event_constants.h"
#include "reader.hpp"
#include "../core/runtime.hpp"
#include "flashvm/avm1.h"
#include <cstring>
namespace fvm_swf
{


/* EN: Read n little-endian bytes from p. RU: Прочитать n байтов от p. */
static unsigned long little(const unsigned char *p, unsigned int n)
{
    unsigned long value = 0;
    for (unsigned int i = 0; i < n; ++i)
    {
        value |= (unsigned long)p[i] << (8 * i);
    }
    return value;
}


/* EN/RU: See timeline.hpp. / См. timeline.hpp. */
FVM_Result inspect_timeline(FVM_Context *context,
                            const fvm_detail::vector<unsigned char> &bytes,
                            size_t at,
                            size_t end,
                            unsigned int version,
                            Timeline &timeline,
                            fvm_detail::vector<Timeline> *sprites,
                            fvm_detail::vector<Export> *exports,
                            fvm_detail::vector<FVM_SWFShape> *shapes,
                            fvm_detail::vector<FVM_SWFBitmap> *bitmaps,
                            size_t bitmap_limit,
                            fvm_detail::map<unsigned long, bool> &known,
                            FVM_SWFTextResources *text,
                            FVM_SWFVideos &videos,
                            FVM_SWFMorphs &morphs,
                            bool mute_root_streams)
{
    /* Empty DefineSprite class symbols have zero frames and an End-only stream.
     * Root playback still requires a frame; do not synthesize one in the dictionary. */
    if (!timeline.frames && !timeline.id)
    {
        return FVM_INVALID_ARGUMENT;
    }
    timeline.labels.resize(timeline.frames);
    fvm_detail::vector<unsigned char> labelled(timeline.frames);
    const unsigned char *p = bytes.begin();
    unsigned int frame = 1;
    bool first_tag = true; /* FileAttributes must be the first root tag. */
    unsigned long token = 0;
    fvm_detail::vector<unsigned char> jpeg_tables;
    bool have_jpeg_tables = false;
    while (at < end)
    {
        if (end - at < 2)
        {
            return FVM_INVALID_ARGUMENT;
        }
        unsigned int header = (unsigned int)little(p + at, 2);
        unsigned int tag = header >> FVM_SWF_TAG_CODE_SHIFT;
        size_t count = header & FVM_SWF_TAG_LENGTH_MASK;
        at += 2;
        if (count == FVM_SWF_TAG_LENGTH_MASK)
        {
            if (end - at < 4)
            {
                return FVM_INVALID_ARGUMENT;
            }
            count = (size_t)little(p + at, 4);
            at += 4;
        }
        if (count > end - at)
        {
            return FVM_INVALID_ARGUMENT;
        }
        bool document_first = first_tag;
        first_tag = false;
        if (tag == FVM_SWF_TAG_END)
        {
            /* Class-only sprites may declare blank frames without ShowFrame tags.
             * Preserve their duration; build_frames supplies empty records. Reject
             * partially populated streams whose declared frame count disagrees. */
            if (count || (frame != timeline.frames + 1 &&
                          (!timeline.id || frame != 1 || !timeline.controls.empty() || !timeline.actions.empty())))
            {
                return FVM_INVALID_ARGUMENT;
            }
            /* Sprite generators may pad an End-terminated control stream with
             * zero bytes. Preserve the enclosing tag boundary and reject data
             * after End; root trailing-byte policy is unchanged. */
            if (at != end)
            {
                if (!timeline.id)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                for (size_t padding = at; padding < end; ++padding)
                {
                    if (p[padding])
                    {
                        return FVM_INVALID_ARGUMENT;
                    }
                }
            }
            return fvm_swf_document_finish(timeline.document);
        }
        if (mute_root_streams && sprites &&
            (tag == FVM_SWF_SOUND_STREAM_HEAD || tag == FVM_SWF_SOUND_STREAM_HEAD2 ||
             tag == FVM_SWF_SOUND_STREAM_BLOCK))
        {
            /* The exact root source was validated before this scene walk. Never
             * apply this opt-in to nested sprite timelines or synthesize playback. */
            if (frame > timeline.frames)
            {
                return FVM_INVALID_ARGUMENT;
            }
            at += count;
            continue;
        }
        if (!sprites &&
            (tag == FVM_SWF_TAG_DEFINE_SPRITE || tag == FVM_SWF_TAG_EXPORT_ASSETS || tag == FVM_SWF_TAG_DEFINE_SHAPE ||
             tag == FVM_SWF_TAG_DEFINE_SHAPE2 || tag == FVM_SWF_TAG_DEFINE_SHAPE3 || tag == FVM_SWF_TAG_DEFINE_SHAPE4 ||
             tag == FVM_SWF_TAG_DEFINE_BITS_LOSSLESS || tag == FVM_SWF_TAG_DEFINE_BITS_LOSSLESS2 ||
             tag == FVM_SWF_TAG_DEFINE_BITS_JPEG2 || tag == FVM_SWF_TAG_DEFINE_BITS_JPEG3 ||
             tag == FVM_SWF_TAG_DEFINE_BITS || tag == FVM_SWF_TAG_JPEG_TABLES))
        {
            return FVM_INVALID_ARGUMENT;
        }
        const unsigned int text_version = text_resource_version(tag);
        if (text_version)
        {
            if (version < text_version || !text || !shapes)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Result r = read_text_resource(p + at, count, tag, version, *text, *shapes, known);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        else if (tag == FVM_SWF_DEFINE_VIDEO || tag == FVM_SWF_VIDEO_FRAME)
        {
            const FVM_Result r = fvm_swf_video_tag(videos, known, p, at, count, tag, version, sprites != 0);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        else if (tag == FVM_SWF_TAG_DEFINE_MORPH || tag == FVM_SWF_TAG_DEFINE_MORPH2)
        {
            const bool extended = tag == FVM_SWF_TAG_DEFINE_MORPH2;
            if (!sprites || version < (extended ? FVM_SWF_VERSION_8 : 3))
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_SWFMorph morph;
            FVM_Result r = fvm_swf_read_morph(p + at, count, extended, morph);
            if (r == FVM_OK)
            {
                r = validate_shape(version, morph.start, bitmaps, known);
            }
            if (r != FVM_OK)
            {
                return r;
            }
            morphs.push_back(morph);
            known[morph.start.id] = true;
        }
        else if (tag == FVM_SWF_TAG_DEFINE_SOUND || tag == FVM_SWF_SOUND_EVENT_TAG)
        {
            /* Root ordinals address the context inspection API; sprite sounds need their own
             * namespace. */
            if (!sprites)
            {
                return FVM_UNSUPPORTED;
            }
            if (!timeline.sound_source && (!context->swf_loaded || context->swf_bytes.size() != bytes.size() ||
                                           std::memcmp(context->swf_bytes.begin(), bytes.begin(), bytes.size())))
            {
                return FVM_INVALID_ARGUMENT;
            }
            timeline.sound_source = true;
            if (tag == FVM_SWF_TAG_DEFINE_SOUND)
            {
                if (count < 2)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                unsigned int id = (unsigned int)little(p + at, 2);
                if (known.find(id) != known.end())
                {
                    return FVM_INVALID_ARGUMENT;
                }
                FVM_SWFSoundInfo sound;
                sound.struct_size = sizeof(sound);
                FVM_Result status = fvm_swf_sound_info(context, id, &sound);
                if (status != FVM_OK)
                {
                    return status;
                }
                known[id] = false; /* Occupy the dictionary ID without making sound a display symbol. */
            }
            else
            {
                FVM_SWFSoundEvent event;
                event.struct_size = sizeof(event);
                FVM_Result status = fvm_swf_sound_event_at(context, timeline.sounds.size(), &event);
                if (status != FVM_OK || event.frame != frame)
                {
                    return status != FVM_OK ? status : FVM_INVALID_ARGUMENT;
                }
                SoundRange range;
                range.frame = frame;
                range.ordinal = (unsigned long)timeline.sounds.size();
                timeline.sounds.push_back(range);
            }
        }
        else if (tag == FVM_SWF_TAG_FILE_ATTRIBUTES || tag == FVM_SWF_TAG_METADATA ||
                 tag == FVM_SWF_TAG_ENABLE_DEBUGGER || tag == FVM_SWF_TAG_ENABLE_DEBUGGER2 ||
                 tag == FVM_SWF_TAG_DEBUG_ID || tag == FVM_SWF_TAG_PROTECT || tag == FVM_SWF_TAG_SCRIPT_LIMITS)
        {
            if (!sprites)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Result r = fvm_swf_document_tag(tag, version, p + at, count, document_first, timeline.document);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        else if (tag == FVM_SWF_TAG_JPEG_TABLES && bitmaps)
        {
            if (have_jpeg_tables)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Result r = fvm_swf_read_jpeg_tables(p + at, count, version, jpeg_tables);
            if (r != FVM_OK)
            {
                return r;
            }
            have_jpeg_tables = true;
        }
        else if ((tag == FVM_SWF_TAG_DEFINE_BITS_LOSSLESS || tag == FVM_SWF_TAG_DEFINE_BITS_LOSSLESS2 ||
                  tag == FVM_SWF_TAG_DEFINE_BITS_JPEG2 || tag == FVM_SWF_TAG_DEFINE_BITS_JPEG3 ||
                  tag == FVM_SWF_TAG_DEFINE_BITS) &&
                 bitmaps)
        {
            if (version < (tag == FVM_SWF_TAG_DEFINE_BITS                                                    ? 1U
                           : tag == FVM_SWF_TAG_DEFINE_BITS_LOSSLESS || tag == FVM_SWF_TAG_DEFINE_BITS_JPEG2 ? 2U
                                                                                                             : 3U))
            {
                return FVM_INVALID_ARGUMENT;
            }
            size_t used = 0;
            for (size_t i = 0; i < bitmaps->size(); ++i)
            {
                used += (*bitmaps)[i].pixels.size();
            }
            if (used >= bitmap_limit)
            {
                return FVM_OUT_OF_MEMORY;
            }
            FVM_SWFBitmap bitmap;
            FVM_Result r =
                tag == FVM_SWF_TAG_DEFINE_BITS
                    ? fvm_swf_read_legacy_jpeg(p + at, count, jpeg_tables, version, bitmap_limit - used, bitmap)
                : tag == FVM_SWF_TAG_DEFINE_BITS_JPEG2 || tag == FVM_SWF_TAG_DEFINE_BITS_JPEG3
                    ? fvm_swf_read_jpeg(p + at, count, tag, version, bitmap_limit - used, bitmap)
                    : fvm_swf_read_bitmap(p + at, count, tag, bitmap_limit - used, bitmap);
            if (r != FVM_OK)
            {
                return r;
            }
            if (known.find(bitmap.id) != known.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            bitmaps->push_back(bitmap);
            known[bitmap.id] = true;
        }
        else if ((tag == FVM_SWF_TAG_DEFINE_SHAPE || tag == FVM_SWF_TAG_DEFINE_SHAPE2 ||
                  tag == FVM_SWF_TAG_DEFINE_SHAPE3 || tag == FVM_SWF_TAG_DEFINE_SHAPE4) &&
                 shapes)
        {
            if ((tag == FVM_SWF_TAG_DEFINE_SHAPE2 && version < 2) ||
                (tag == FVM_SWF_TAG_DEFINE_SHAPE3 && version < 3) ||
                (tag == FVM_SWF_TAG_DEFINE_SHAPE4 && version < FVM_SWF_VERSION_8))
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_SWFShape shape;
            FVM_Result r = fvm_swf_read_shape(p + at, count, tag, shape);
            if (r != FVM_OK)
            {
                return r;
            }
            r = validate_shape(version, shape, bitmaps, known);
            if (r != FVM_OK)
            {
                return r;
            }
            shapes->push_back(shape);
            known[shape.id] = true;
        }
        else if (tag == FVM_SWF_TAG_DEFINE_SPRITE && sprites)
        {
            if (version < 3 || count < 6)
            {
                return FVM_INVALID_ARGUMENT;
            }
            Timeline sprite;
            sprite.id = (unsigned int)little(p + at, 2);
            sprite.frames = (unsigned int)little(p + at + 2, 2);
            if (!sprite.id)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (known.find(sprite.id) != known.end())
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_Result r =
                inspect_timeline(context, bytes, at + 4, at + count, version, sprite, 0, 0, 0, 0, bitmap_limit, known, 0, videos, morphs);
            if (r != FVM_OK)
            {
                return r;
            }
            sprites->push_back(sprite);
            known[sprite.id] = true;
        }
        else if (tag == FVM_SWF_TAG_DO_INIT_ACTION)
        {
            if (!sprites || version < 6 || count < 2 || count - 2 > 65536)
            {
                return FVM_INVALID_ARGUMENT;
            }
            unsigned int id = (unsigned int)little(p + at, 2);
            bool found = false;
            for (size_t i = 0; i < sprites->size(); ++i)
            {
                if ((*sprites)[i].id == id)
                {
                    found = true;
                }
            }
            if (!found)
            {
                return FVM_INVALID_ARGUMENT;
            }
            FVM_AVM1Info info;
            info.struct_size = sizeof(info);
            FVM_Result r = fvm_avm1_inspect_block(p + at + 2, count - 2, &info);
            if (r != FVM_OK)
            {
                return r;
            }
            ActionRange range;
            range.frame = frame;
            range.offset = at + 2;
            range.size = count - 2;
            timeline.initializers.push_back(range);
        }
        else if (tag == FVM_SWF_TAG_EXPORT_ASSETS && exports)
        {
            if (version < 5 || count < 2)
            {
                return FVM_INVALID_ARGUMENT;
            }
            unsigned int entries = (unsigned int)little(p + at, 2);
            size_t pos = at + 2;
            for (unsigned int i = 0; i < entries; ++i)
            {
                if (at + count - pos < 3)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                Export asset;
                asset.id = (unsigned int)little(p + pos, 2);
                pos += 2;
                const unsigned char *zero = (const unsigned char *)std::memchr(p + pos, 0, at + count - pos);
                if (!zero || zero == p + pos)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                asset.name = (const char *)(p + pos);
                pos = (size_t)(zero - p) + 1;
                if (known.find(asset.id) == known.end())
                {
                    return FVM_INVALID_ARGUMENT;
                }
                /* Sound linkage needs Sound.attachSound support, not a visual symbol binding. */
                if (!known.find(asset.id)->second)
                {
                    return FVM_UNSUPPORTED;
                }
                exports->push_back(asset);
            }
            if (pos != at + count)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        else
        {
            if (frame > timeline.frames)
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (tag == FVM_SWF_TAG_SHOW_FRAME)
            {
                if (count)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                ++frame;
            }
            else if (tag == FVM_SWF_TAG_PLACE_OBJECT || tag == FVM_SWF_TAG_REMOVE_OBJECT ||
                     tag == FVM_SWF_TAG_PLACE_OBJECT2 || tag == FVM_SWF_TAG_PLACE_OBJECT3 ||
                     tag == FVM_SWF_TAG_REMOVE_OBJECT2)
            {
                FVM_SWFPlacement control;
                FVM_Result r = fvm_swf_read_placement(p + at, count, tag, version, known, control);
                if (r != FVM_OK)
                {
                    return r;
                }
                control.frame = frame;
                if (control.flags & 2)
                {
                    control.token = ++token;
                }
                timeline.controls.push_back(control);
            }
            else if (tag == FVM_SWF_TAG_SET_BACKGROUND_COLOR)
            {
                if (count != 3)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                FVM_SWFPlacement control;
                control.frame = frame;
                control.tag = tag;
                control.background = ((unsigned long)p[at] << 16) | ((unsigned long)p[at + 1] << 8) | p[at + 2];
                timeline.controls.push_back(control);
            }
            else if (tag == FVM_SWF_TAG_DO_ACTION)
            {
                if (count > 65536)
                {
                    return FVM_INVALID_ARGUMENT;
                }
                FVM_AVM1Info action_info;
                action_info.struct_size = sizeof(action_info);
                FVM_Result r = fvm_avm1_inspect_block(p + at, count, &action_info);
                if (r != FVM_OK)
                {
                    return r;
                }
                ActionRange range;
                range.frame = frame;
                range.offset = at;
                range.size = count;
                timeline.actions.push_back(range);
            }
            else if (tag == FVM_SWF_TAG_FRAME_LABEL)
            {
                const unsigned char *zero = (const unsigned char *)std::memchr(p + at, 0, count);
                if (!zero || labelled[frame - 1])
                {
                    return FVM_INVALID_ARGUMENT;
                }
                size_t length = (size_t)(zero - (p + at));
                if (count != length + 1 && !(version >= 6 && count == length + 2 && zero[1] <= 1))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                labelled[frame - 1] = 1;
                timeline.labels[frame - 1] = (const char *)(p + at);
            }
            else
            {
                return FVM_UNSUPPORTED;
            }
        }
        at += count;
    }
    return FVM_INVALID_ARGUMENT;
}
}
