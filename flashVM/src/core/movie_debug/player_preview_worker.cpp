/* Copyright (c) 2026 bhgv
 * [GC:] EN: Execute Test Movie on its own VM thread and copy only completed output.
 * RU: Выполнять Test Movie в своём потоке VM и копировать завершённые результаты.
 */
#include "player_preview_state.hpp"
#include "preview_clock.hpp"
#include "preview_motion_clock.hpp"
#include "../../../ports/monotonic_port.h"
#include "../../gc/background/background.h"
#include "../../jit/mode_internal.hpp"
#include "flashvm/swf.h"
#include <cstring>
#include <new>

namespace fvm_preview
{
namespace
{


/* EN: Consume cancellation at an action boundary without blocking the guest.
 * RU: Принять отмену на границе действия без ожидания блокировки. */
FVM_Result checkpoint(void *state, bool &pause)
{
    State &preview = *static_cast<State *>(state);
    pause = false;
    if (!fvm_port_sync_try_lock(preview.sync))
    {
        return FVM_OK;
    }
    const bool cancelled = preview.cancelled;
    fvm_port_sync_unlock(preview.sync);
    return cancelled ? FVM_ERROR : FVM_OK;
}


/* EN: Under the held mailbox latch, copy guest's trace when it changes.
 * RU: Под блокировкой почтового ящика скопировать изменившийся вывод guest. */
void copy_trace(State &preview, const PairedMovieGuest &guest)
{
    if (preview.trace_revision != guest.trace_revision)
    {
        std::memcpy(preview.trace, guest.trace, guest.trace_size);
        preview.trace_size = guest.trace_size;
        preview.trace_revision = guest.trace_revision;
    }
}


/* EN: Take copied input or reach the next guest deadline. Return false on close or clock failure.
 * RU: Забрать копии ввода либо дождаться срока гостя. При закрытии или сбое часов вернуть false. */
bool take(State &preview, Pointer *inputs, size_t &count, const FVM_PreviewClock &clock,
    const FVM_PreviewMotionClock &motion, double &now)
{
    fvm_port_sync_lock(preview.sync);
    const double wake = motion.wake(clock.deadline());
    bool timed = fvm_port_monotonic_ms(&now) != 0;
    while (timed && !preview.cancelled && !preview.input_count && now < wake)
    {
        timed = fvm_port_sync_wait_ms(preview.sync, static_cast<unsigned long>(wake - now) + 1) &&
            fvm_port_monotonic_ms(&now);
    }
    const bool active = timed && !preview.cancelled;
    count = preview.input_count;
    std::memcpy(inputs, preview.inputs, count * sizeof(*inputs));
    preview.input_count = 0;
    fvm_port_sync_unlock(preview.sync);
    return active;
}


/* EN: Copy changed pixels into next without querying the guest VM.
 * RU: Скопировать изменившиеся пиксели в next без запроса к VM гостя. */
void stage_pixels(fvm_detail::vector<unsigned char> &next, fvm_detail::vector<unsigned char> &pixels,
    fvm_detail::vector<unsigned char> &previous)
{
    if (previous.size() != pixels.size() || std::memcmp(previous.begin(), pixels.begin(), pixels.size()) != 0)
    {
        next = pixels;
        previous.swap(pixels);
    }
}


/* EN: Offer only changed display pixels. / RU: Передать только изменившиеся пиксели. */
void publish_pixels(State &preview, fvm_detail::vector<unsigned char> &pixels,
    fvm_detail::vector<unsigned char> &previous)
{
    fvm_detail::vector<unsigned char> next;
    stage_pixels(next, pixels, previous);
    if (!next.empty())
    {
        fvm_port_sync_lock(preview.sync);
        preview.pixels.swap(next);
        fvm_port_sync_unlock(preview.sync);
    }
}


/* EN: Capture one authored frame. Save its exact image if it has subframes.
 * RU: Захватить кадр таймлайна. При наличии промежуточных отсчётов сохранить конечный растр. */
bool publish(State &preview, PairedMovieGuest &guest, double deadline, FVM_PreviewMotionClock &motion,
    fvm_detail::vector<unsigned char> &target, fvm_detail::vector<unsigned char> &previous)
{
    FVM_MovieClipPlaybackInfo playback;
    playback.struct_size = sizeof(playback);
    if (fvm_movieclip_get_playback_info(guest.context, guest.root, &playback) != FVM_OK || guest.render() != FVM_OK)
    {
        return false;
    }
    fvm_detail::vector<unsigned char> next;
    double now;
    if (guest.moving && fvm_port_monotonic_ms(&now) && motion.begin(now, deadline))
    {
        target.swap(guest.pixels);
    }
    else
    {
        stage_pixels(next, guest.pixels, previous);
    }
    fvm_port_sync_lock(preview.sync);
    if (!next.empty())
    {
        preview.pixels.swap(next);
    }
    preview.frame = playback.frame;
    copy_trace(preview, guest);
    fvm_port_sync_unlock(preview.sync);
    return fvm_gc_background_step(guest.context, 0) == FVM_OK;
}


/* [GC:] EN: Drive the guest from copied input and its own authored clock.
 * RU: Продвигать гостя по копиям ввода и его собственной частоте кадров. */
void play(State &preview, PairedMovieGuest &guest)
{
    {
        fvm_detail::vector<unsigned char> swf;
        preview.swf.swap(swf);
        if (!guest.open(swf, preview.mode, preview.font))
        {
            return;
        }
    }
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    double now;
    if (fvm_swf_info(guest.context, &info) != FVM_OK || !fvm_port_monotonic_ms(&now))
    {
        return;
    }
    fvm_debug_set_checkpoint_probe(guest.context, checkpoint, &preview);
    guest.enable_layers();
    const double rate = info.frame_rate_fixed8 ? info.frame_rate_fixed8 / 256.0 : 50.0;
    FVM_PreviewClock clock(now, rate);
    FVM_PreviewMotionClock motion;
    fvm_port_sync_lock(preview.sync);
    preview.width = guest.surface.width;
    preview.height = guest.surface.height;
    preview.rate = rate;
    fvm_port_sync_unlock(preview.sync);

    fvm_detail::vector<unsigned char> previous, target;
    Pointer inputs[PointerCapacity];
    size_t count = 0;
    while (take(preview, inputs, count, clock, motion, now))
    {
        if (motion.active() && now >= motion.wake(clock.deadline()))
        {
            const double fraction = motion.fraction(now);
            if (fraction < 1 && guest.sample(fraction) == FVM_OK)
            {
                publish_pixels(preview, guest.pixels, previous);
            }
            else
            {
                motion.clear();
                publish_pixels(preview, target, previous);
            }
        }
        for (size_t i = 0; i < count; ++i)
        {
            if (!guest.pointer(inputs[i].phase, inputs[i].x, inputs[i].y))
            {
                return;
            }
        }
        if (clock.due(now))
        {
            clock.advance(now);
            if (guest.advance() != FVM_OK || !publish(preview, guest, clock.deadline(), motion, target, previous))
            {
                return;
            }
        }
    }
}
}


/* [GC:] EN/RU: See player_preview_state.hpp. / См. player_preview_state.hpp. */
void run(void *state)
{
    State &preview = *static_cast<State *>(state);
    {
        PairedMovieGuest guest;
        try
        {
            play(preview, guest);
        }
        catch (const std::bad_alloc &)
        {
        }
        fvm_port_sync_lock(preview.sync);
        copy_trace(preview, guest);
        preview.failed = !preview.cancelled;
        fvm_port_sync_unlock(preview.sync);
    }
    relinquish(preview);
}
}
