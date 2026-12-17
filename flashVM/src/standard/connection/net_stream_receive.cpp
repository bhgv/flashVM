/* Copyright (c) 2026 bhgv
 * EN: Select presentation tracks and sample actual video cadence on the owner.
 * RU: Выбирать дорожки вывода и измерять фактическую частоту видео в потоке владельца.
 */
#include "net_stream.hpp"

namespace fvm_net
{
namespace
{
const double PictureStaleIntervals = 2; /* Expire a measured cadence after two expected intervals. */
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result receive_track(FVM_NetStreamState &stream, bool audio, bool enable, double rate)
{
    FVM_Context *context = stream.object->owner;
    if (audio)
    {
        if (enable != stream.receive_audio)
        {
            if (!enable)
            {
                const FVM_Result stopped = stream.media.audio.stop(context, stream.object);
                if (stopped != FVM_OK)
                {
                    return stopped;
                }
            }
            stream.media.audio.seek(stream.time, stream.media.origin);
            stream.receive_audio = enable;
            stream.sampled = clock();
        }
        return FVM_OK;
    }
    if (rate >= 0)
    {
        stream.receive_fps = rate;
        enable = rate > 0;
    }
    if (stream.receive_video == enable)
    {
        return FVM_OK;
    }
    stream.receive_video = enable;
    stream.last_picture = -1;
    stream.picture_interval = 0;
    stream.pending_picture = false;
    stream.sampled = clock();
    return present(context, stream);
}


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
bool can_present(const FVM_NetStreamState &stream)
{
    return (stream.receive_audio && stream.media.audio.has_samples()) ||
        (stream.receive_video && !stream.media.frames.empty());
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result present_received(FVM_NetStreamState &stream, double now, bool changed, bool seek)
{
    if (!stream.receive_video)
    {
        return FVM_OK;
    }
    stream.pending_picture = stream.pending_picture || changed;
    if (!stream.pending_picture || (stream.paused && !changed))
    {
        return FVM_OK;
    }
    const double interval = now - stream.last_picture;
    if (!seek && stream.last_picture >= 0 && stream.receive_fps > 0 &&
        interval < FVM_FLV_TIME_SCALE / stream.receive_fps)
    {
        return FVM_OK;
    }
    const FVM_Result result = present(stream.object->owner, stream);
    if (result == FVM_OK)
    {
        stream.pending_picture = false;
        if (!stream.media.pixels.empty())
        {
            stream.picture_interval = seek || stream.last_picture < 0 || interval <= 0 ? 0 : interval;
            stream.last_picture = now;
        }
    }
    return result;
}


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
double current_fps(const FVM_NetStreamState &stream)
{
    return stream.ticking && !stream.paused && stream.receive_video && stream.picture_interval > 0 &&
        clock() - stream.last_picture <= PictureStaleIntervals * stream.picture_interval ?
        FVM_FLV_TIME_SCALE / stream.picture_interval : 0;
}
}
