/* Copyright (c) 2026 bhgv
 * [GC:] EN: Execute Test Movie on its own VM thread and copy only completed output.
 * RU: Выполнять Test Movie в своём потоке VM и копировать завершённые результаты.
 */
#include "player_preview_state.hpp"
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


/* EN: Take the FIFO and one pending tick, sleeping until input or cancellation.
 * Copy into inputs outside the VM heap and return false on close.
 * RU: Дождаться ввода либо отмены, забрать очередь и один назначенный такт.
 * Скопировать ввод в inputs вне кучи VM. При закрытии вернуть false. */
bool take(State &preview, Pointer *inputs, size_t &count, bool &advance)
{
    fvm_port_sync_lock(preview.sync);
    while (!preview.cancelled && !preview.advance && !preview.input_count)
    {
        fvm_port_sync_wait(preview.sync);
    }
    const bool active = !preview.cancelled;
    count = preview.input_count;
    advance = preview.advance;
    std::memcpy(inputs, preview.inputs, count * sizeof(*inputs));
    preview.input_count = 0;
    preview.advance = false;
    fvm_port_sync_unlock(preview.sync);
    return active;
}


/* [GC:] EN: Render this guest and offer its completed frame, changed pixels
 * and trace. Return false on execution or raster failure.
 * RU: Отрисовать гостя и опубликовать готовый кадр, изменившийся растр и
 * вывод. При ошибке исполнения или растера вернуть false. */
bool publish(State &preview, PairedMovieGuest &guest, fvm_detail::vector<unsigned char> &previous)
{
    FVM_MovieClipPlaybackInfo playback;
    playback.struct_size = sizeof(playback);
    if (fvm_movieclip_get_playback_info(guest.context, guest.root, &playback) != FVM_OK || guest.render() != FVM_OK)
    {
        return false;
    }
    fvm_detail::vector<unsigned char> changed;
    if (previous.size() != guest.pixels.size() ||
        std::memcmp(previous.begin(), guest.pixels.begin(), guest.pixels.size()) != 0)
    {
        changed = guest.pixels;
        previous.swap(guest.pixels);
    }
    fvm_port_sync_lock(preview.sync);
    if (!changed.empty())
    {
        preview.pixels.swap(changed);
    }
    preview.frame = playback.frame;
    copy_trace(preview, guest);
    fvm_port_sync_unlock(preview.sync);
    return fvm_gc_background_step(guest.context, 0) == FVM_OK;
}


/* [GC:] EN: Drive an owner-local guest only for copied input or requested ticks.
 * RU: Продвигать гостя только по скопированному вводу или запросам такта. */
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
    if (fvm_swf_info(guest.context, &info) != FVM_OK)
    {
        return;
    }
    fvm_debug_set_checkpoint_probe(guest.context, checkpoint, &preview);
    guest.enable_layers();
    fvm_port_sync_lock(preview.sync);
    preview.width = guest.surface.width;
    preview.height = guest.surface.height;
    preview.rate = info.frame_rate_fixed8 / 256.0;
    fvm_port_sync_unlock(preview.sync);

    fvm_detail::vector<unsigned char> previous;
    Pointer inputs[PointerCapacity];
    size_t count = 0;
    bool advance = false;
    while (take(preview, inputs, count, advance))
    {
        for (size_t i = 0; i < count; ++i)
        {
            if (!guest.pointer(inputs[i].phase, inputs[i].x, inputs[i].y))
            {
                return;
            }
        }
        if (advance && (guest.advance() != FVM_OK || !publish(preview, guest, previous)))
        {
            return;
        }
    }
}
}


/* [GC:] EN/RU: See player_preview_state.hpp. / См. player_preview_state.hpp. */
void run(void *state)
{
    State &preview = *static_cast<State *>(state);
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
}
