/* Copyright (c) 2026 bhgv
 * EN: Decode FLV Asao tags while preserving their timeline and overlap history.
 * RU: Декодировать теги Asao из FLV с сохранением времени и состояния перекрытия.
 */
#include "flv_audio.hpp"
#include "../../core/execution_work_scope.hpp"
#include "../../multimedia/audio/flv_codec.hpp"
#include "../../multimedia/audio/flv_codec_constants.h"
#include <cstring>
#include <new>

namespace
{


/* EN: Own the first decoder until the caller adopts it after a successful packet.
 * RU: Владеть первым декодером, пока вызывающий не примет его после успешного пакета. */
struct PendingNellymoser
{
    FVM_FLVCodec *codec; /* Owned temporary decoder, or null during established playback. */


    /* EN: Construct with no pending decoder. / RU: Создать пустое состояние. */
    PendingNellymoser() : codec(0)
    {
    }


    /* EN: Release any decoder the caller did not adopt. / RU: Освободить непринятый декодер. */
    ~PendingNellymoser()
    {
        fvm_flv_codec_close(codec);
    }
};
}


/* EN/RU: See flv_audio.hpp. / См. flv_audio.hpp. */
FVM_Result FVM_FLVAudio::nellymoser_packet(FVM_Context *context, unsigned int format, unsigned int rate,
                                         const unsigned char *data, size_t size, unsigned long timestamp,
                                         size_t budget)
{
    PendingNellymoser pending;
    if (!nellymoser_)
    {
        const FVM_Result opened = fvm_flv_nellymoser_open(rate, &pending.codec);
        if (opened != FVM_OK)
        {
            return opened == FVM_UNSUPPORTED ? FVM_OK : opened;
        }
    }
    if (!size || size > FVM_FLV_NELLYMOSER_MAX_PACKET || size % FVM_FLV_NELLYMOSER_PACKET_BYTES ||
        (channels_ && (format_ != format || rate_ != rate || timestamp < last_)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t blocks = size / FVM_FLV_NELLYMOSER_PACKET_BYTES;
    const size_t frames = blocks * FVM_FLV_NELLYMOSER_PACKET_FRAMES;
    const unsigned long base = channels_ ? first_ : timestamp;
    size_t start = 0;
    if (!tag_start(timestamp - base, rate, count(), budget / sizeof(short), start))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionWorkScope work(context);
    for (size_t block = 0; block < blocks; ++block)
    {
        const FVM_Result step = work.step();
        if (step != FVM_OK)
        {
            return step;
        }
    }
    const size_t saved = pcm_.size();
    try
    {
        size_t skip = 0;
        const FVM_Result grown = grow(start, frames, 1, budget, skip);
        if (grown != FVM_OK)
        {
            return grown;
        }
        FVM_MediaFrame frame;
        FVM_FLVCodec *decoder = nellymoser_ ? nellymoser_ : pending.codec;
        const FVM_Result decoded = fvm_flv_codec_decode(decoder, data, size, &frame);
        if (decoded != FVM_OK || frame.samples != frames || frame.channels != 1 || frame.sample_rate != rate)
        {
            pcm_.resize(saved);
            return decoded == FVM_OK || decoded == FVM_NOT_FOUND ? FVM_INVALID_ARGUMENT : decoded;
        }
        if (skip < frames)
        {
            std::memcpy(pcm_.begin() + start + skip, frame.data + skip * sizeof(short),
                        (frames - skip) * sizeof(short));
        }
        if (pending.codec)
        {
            nellymoser_ = pending.codec;
            pending.codec = 0;
        }
        first_ = base;
        last_ = timestamp;
        rate_ = rate;
        channels_ = 1;
        format_ = format;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        pcm_.resize(saved);
        return FVM_OUT_OF_MEMORY;
    }
}
