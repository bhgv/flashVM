/* Copyright (c) 2026 bhgv
 * EN: Import video definitions and frame records without decoding ahead.
 * RU: Импорт описаний видео и пакетов без предварительного декодирования всех кадров.
 */
#include "video.hpp"
#include "timeline.hpp"
#include "reader.hpp"
#include "shape_graph.hpp"
#include "../core/runtime.hpp"
#include "../standard/scene_constants.h"

#define FVM_VIDEO_FLAG_SMOOTH 0x01U /* Enable interpolated samples when scaling. */
#define FVM_VIDEO_FLAG_RESERVED 0xf0U /* High four reserved descriptor bits. */
#define FVM_VIDEO_AUTHORED_DEBLOCK_MAX 5U /* Highest deblocking selector assigned in the SWF tag. */

namespace
{


/* EN: Parse one definition and publish its symbol only after complete validation.
 * RU: Прочитать описание и сохранить символ после полной проверки. */
FVM_Result definition(FVM_SWFReader &reader, unsigned id, unsigned version, FVM_SWFVideos &videos,
    fvm_detail::map<unsigned long, bool> &known)
{
    FVM_SWFVideo video;
    video.count = (unsigned)reader.integer(2);
    video.width = (unsigned)reader.integer(2);
    video.height = (unsigned)reader.integer(2);
    unsigned flags = (unsigned)reader.integer(1);
    video.codec = (unsigned)reader.integer(1);
    video.smoothing = (flags & FVM_VIDEO_FLAG_SMOOTH) != 0;
    video.deblocking = flags >> 1;
    if (!reader.finished() || known.find(id) != known.end() || !video.width || !video.height ||
        (flags & FVM_VIDEO_FLAG_RESERVED) || video.deblocking > FVM_VIDEO_AUTHORED_DEBLOCK_MAX ||
        (video.codec == FVM_VIDEO_EMPTY && video.count))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (video.width > FVM_VIDEO_MAX_EXTENT || video.height > FVM_VIDEO_MAX_EXTENT ||
        (video.codec != FVM_VIDEO_EMPTY && (video.codec < FVM_VIDEO_SORENSON || video.codec > FVM_VIDEO_SCREEN2)))
    {
        return FVM_UNSUPPORTED;
    }
    if ((video.codec == FVM_VIDEO_SCREEN && version < FVM_SWF_VERSION_7) ||
        (video.codec >= FVM_VIDEO_VP6 && version < FVM_SWF_VERSION_8))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (video.count && !fvm_video_decoder_has(video.codec))
    {
        return FVM_UNSUPPORTED;
    }
    videos[id] = video;
    known[id] = true;
    return FVM_OK;
}
}


/* EN/RU: See video.hpp. / См. video.hpp. */
FVM_Result fvm_swf_video_tag(FVM_SWFVideos &videos, fvm_detail::map<unsigned long, bool> &known,
    const unsigned char *source, size_t at, size_t count, unsigned tag, unsigned version, bool root)
{
    if (version < FVM_SWF_VERSION_6)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_SWFReader reader(source + at, count);
    unsigned id = (unsigned)reader.integer(2);
    /* The FFmpeg SWF muxer uses dictionary ID zero for its video stream. */
    if (!reader.good())
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (tag == FVM_SWF_DEFINE_VIDEO)
    {
        return root ? definition(reader, id, version, videos, known) : FVM_INVALID_ARGUMENT;
    }
    FVM_SWFVideos::iterator entry = videos.find(id);
    unsigned frame = (unsigned)reader.integer(2);
    if (!reader.good() || entry == videos.end() || frame >= entry->second.count ||
        entry->second.packets.find(frame) != entry->second.packets.end() || reader.position() >= count)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t size = count - reader.position();
    if (size > FVM_VIDEO_MAX_PACKET)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_SWFVideoPacket packet = {at + reader.position(), size};
    entry->second.packets[frame] = packet;
    return FVM_OK;
}


/* [GC:] EN: Store compressed data beneath the immutable definition, with no decoder resource.
 * RU: Сохранить сжатые данные под неизменяемым описанием без ресурса декодера. */
FVM_Result fvm_swf_video_build(FVM_Context *context, FVM_Object *definitions,
    const fvm_detail::vector<unsigned char> &source, const FVM_SWFVideos &videos)
{
    for (FVM_SWFVideos::const_iterator i = videos.begin(); i != videos.end(); ++i)
    {
        const FVM_SWFVideo &video = i->second;
        FVM_Object *symbol = 0, *packets = 0;
        /* EN: Make a transparent outline so an empty Video still has authored bounds.
         * RU: Сохранить размеры пустого Video с помощью прозрачного контура. */
        FVM_SWFShape shape;
        fvm_swf_bitmap_geometry(1, video.width, video.height, 0, shape);
        shape.paints[0].alpha = 0;
        FVM_Result result = fvm_swf_shape_build(context, shape, &symbol);
        if (result == FVM_OK)
        {
            result = fvm_object_create(context, &packets);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        const char *names[] = {"id", "kind", "total", "video_width", "video_height", "video_count", "video_codec",
            "video_deblocking", "video_smoothing"};
        const unsigned long values[] = {i->first, (unsigned long)FVM_SCENE_SYMBOL_SHAPE, 1, video.width, video.height,
            video.count, video.codec, video.deblocking, video.smoothing};
        for (size_t field = 0; field < sizeof(values) / sizeof(values[0]); ++field)
        {
            FVM_Value value;
            fvm_value_number(&value, values[field]);
            symbol->properties[names[field]] = value;
        }
        symbol->properties["video_packets"] = fvm_swf::managed(packets);
        for (fvm_detail::map<unsigned long, FVM_SWFVideoPacket>::const_iterator frame = video.packets.begin();
            frame != video.packets.end(); ++frame)
        {
            result = fvm_swf::store_block(context, packets, frame->first, source.begin() + frame->second.offset,
                frame->second.size);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        definitions->indexed[i->first] = fvm_swf::managed(symbol);
    }
    return FVM_OK;
}
