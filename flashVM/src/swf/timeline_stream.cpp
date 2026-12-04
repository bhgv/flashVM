/* Copyright (c) 2026 bhgv
 * EN: Import complete PCM stream blocks into an owned child timeline graph.
 * RU: Импорт полных блоков потока PCM в управляемый граф дочерней шкалы.
 */
#include "timeline_stream.hpp"
#include "sound_stream_internal.hpp"
#include "sound_stream_constants.h"
#include "sound_constants.h"
#include "retained_bytes.hpp"
#include "../core/runtime.hpp"
#include "../standard/movieclip_storage.hpp"

namespace fvm_swf
{


/* EN/RU: See timeline_stream.hpp. / См. timeline_stream.hpp. */
FVM_Result read_timeline_stream(const unsigned char *source, size_t offset, size_t size,
    unsigned int tag, unsigned int version, unsigned int frame, TimelinePCM &stream)
{
    if (tag != FVM_SWF_SOUND_STREAM_BLOCK)
    {
        const FVM_Result result = fvm_swf_stream_header(source + offset, size, tag, version, stream.header);
        if (result != FVM_OK)
        {
            return result;
        }
        if (stream.header.format != FVM_SWF_SOUND_PCM_NATIVE && stream.header.format != FVM_SWF_SOUND_PCM_LE)
        {
            return FVM_UNSUPPORTED;
        }
        ++stream.segment;
        return FVM_OK;
    }
    if (!stream.segment || (!stream.blocks.empty() && stream.blocks.back().frame == frame) ||
        size % (stream.header.channels * (stream.header.bits_per_sample / FVM_SWF_SOUND_BYTE_BITS)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const TimelinePCMBlock block = {offset, size, frame, stream.segment, stream.header.format,
        stream.header.sample_rate, stream.header.bits_per_sample, stream.header.channels};
    stream.blocks.push_back(block);
    return FVM_OK;
}


/* EN: Test whether two blocks span consecutive frames under one stream header.
 * RU: Проверить, относятся ли блоки к соседним кадрам одного заголовка. */
static bool adjacent(const TimelinePCMBlock &first, const TimelinePCMBlock &second)
{
    return first.size && second.size && first.segment == second.segment && first.frame + 1 == second.frame;
}


/* [GC:] EN/RU: See timeline_stream.hpp. / См. timeline_stream.hpp. */
FVM_Result build_timeline_stream(FVM_Context *context, FVM_Object *frames,
    const fvm_detail::vector<unsigned char> &source, const TimelinePCM &stream)
{
    using namespace fvm_movieclip_storage;
    if (stream.blocks.empty())
    {
        return FVM_OK;
    }
    FVM_Object *table = 0;
    FVM_Result result = fvm_object_create(context, &table);
    if (result != FVM_OK)
    {
        return result;
    }
    for (size_t i = 0; i < stream.blocks.size(); ++i)
    {
        const TimelinePCMBlock &block = stream.blocks[i];
        if (!block.size)
        {
            continue;
        }
        FVM_Object *record = 0;
        result = fvm_object_create(context, &record);
        if (result != FVM_OK)
        {
            return result;
        }
        result = store_block(context, record, 0, source.begin() + block.offset, block.size);
        if (result != FVM_OK)
        {
            return result;
        }
        record->properties["format"] = number(block.format);
        record->properties["rate"] = number(block.rate);
        record->properties["bits"] = number(block.bits);
        record->properties["channels"] = number(block.channels);
        record->properties["previous"] = number(i && adjacent(stream.blocks[i - 1], block));
        record->properties["following"] = number(i + 1 < stream.blocks.size() && adjacent(block, stream.blocks[i + 1]));
        table->indexed[block.frame] = object(record);
    }
    if (!table->indexed.empty())
    {
        frames->properties["pcm_stream"] = object(table);
    }
    return FVM_OK;
}
}
