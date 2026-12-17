/* Copyright (c) 2026 bhgv
 * EN: Measure camera motion from bounded RGB sampling without suppressing video.
 * RU: Измерять движение по ограниченной выборке RGB без остановки видео.
 */
#include "camera.hpp"
#include "connection/net_stream.hpp"
#include "../avm2/library_services.hpp"
#include "../avm2/service_events.hpp"
#include "../core/optional_method.hpp"
#include "../multimedia/common/session.hpp"
#include <limits>

namespace fvm_camera
{
namespace
{
const size_t SampleLimit = 4096;   /* Maximum evenly spaced pixels examined per source frame. */
const size_t ColorChannels = 3;   /* Count of RGB positions. Alpha is ignored. */
const int ChannelMaximum = 255;   /* Largest change in one RGBA8 colour component. */
const double Milliseconds = 1000; /* Timestamp conversion for the script's quiet interval. */


/* EN: Measure mean per-component change on two equally sized captured pictures.
 * RU: Измерить среднее изменение по компонентам двух кадров одинакового размера. */
double measure(const State &source, const fvm_detail::vector<unsigned char> &next)
{
    const size_t count = next.size() / FVM_MEDIA_RGBA_BYTES_PER_PIXEL;
    const size_t stride = (count + SampleLimit - 1) / SampleLimit;
    unsigned long sum = 0;
    size_t sampled = 0;
    for (size_t pixel = 0; pixel < count; pixel += stride)
    {
        const size_t offset = pixel * FVM_MEDIA_RGBA_BYTES_PER_PIXEL;
        for (size_t channel = 0; channel < ColorChannels; ++channel)
        {
            const int delta = next[offset + channel] - source.pixels[offset + channel];
            sum += delta < 0 ? -delta : delta;
        }
        ++sampled;
    }
    return sampled ? static_cast<double>(sum) * FVM_CAMERA_MOTION_MAX / (sampled * ColorChannels * ChannelMaximum) : 0;
}
}


/* EN/RU: See camera.hpp. / См. camera.hpp. */
bool sample_motion(State &source, const FVM_MediaFrame *frame, const fvm_detail::vector<unsigned char> &next)
{
    const bool was_active = source.motion_active;
    if (!frame)
    {
        source.activity_level = -1;
        source.motion_at = 0;
        source.motion_active = false;
        return was_active;
    }
    const bool comparable = source.width == frame->width && source.height == frame->height &&
        !next.empty() && next.size() == source.pixels.size();
    source.activity_level = comparable ? measure(source, next) : 0;
    const double now = frame->has_timestamp && frame->seconds >= 0 &&
        frame->seconds < std::numeric_limits<double>::max() / Milliseconds ?
        frame->seconds * Milliseconds : fvm_net::clock();
    const bool motion = source.motion_level == 0 || source.activity_level > source.motion_level;
    source.motion_active = motion || (comparable && was_active &&
        now >= source.motion_at && now - source.motion_at < source.motion_timeout);
    if (motion)
    {
        source.motion_at = now;
    }
    return source.motion_active != was_active;
}


/* [GC:] EN/RU: See camera.hpp. / См. camera.hpp. */
FVM_Result notify_motion(FVM_Object &camera, bool active)
{
    FVM_Value flag;
    fvm_value_boolean(&flag, active);
    return fvm_avm2::service_value_id(camera.owner, &camera) == fvm_avm2::NativeCamera ?
        fvm_avm2::service_event(camera, fvm_avm2::NativeActivityEvent, "activity", &flag) :
        fvm_object_call_optional_args(camera.owner, &camera, "onActivity", 1, &flag);
}
}
