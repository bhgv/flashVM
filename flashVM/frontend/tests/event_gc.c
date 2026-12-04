/* Actual player/VM/raster with deterministic input allocations between slow frames.
 * [GC:] Only player safe-point calls are observed; the real collector remains enabled. */
#include "flashvm/gc.h"
#include "../common/window.h"
#include "../../ports/thread_port.h"
#include "../../src/gc/background/background.h"

#define fvm_desktop_window_pump_clip_input event_gc_base_pump
#define fvm_desktop_window_events event_gc_base_events
#include "update_capture.c"

#undef fvm_desktop_window_pump_clip_input
#undef fvm_desktop_window_events


static FVM_Result event_gc_step(FVM_Context *, int *);
#define fvm_gc_background_step event_gc_step
#include "../common/player.c"

#undef fvm_gc_background_step


/* Give the native worker time during waits and keep the virtual frame clock deterministic. */
int fvm_desktop_window_events(FVM_DesktopWindow *window, int timeout)
{
    if (timeout > 0)
    {
        fvm_port_thread_sleep_us(1000);
    }
    return event_gc_base_events(window, timeout > 5 ? 5 : timeout);
}


/* [GC:] Model transient listener objects without retaining a raw pointer across collection.
 * Root and HostInput preservation are exercised by subsequent real frames/publication. */
FVM_Result fvm_desktop_window_pump_clip_input(
    FVM_DesktopWindow *window, FVM_Context *context, FVM_Object *root, double x, double y)
{
    static unsigned long allocation_at;
    const unsigned long now = (unsigned long)milliseconds;
    unsigned long threshold, i;
    FVM_Object *temporary;
    FVM_Result result = event_gc_base_pump(window, context, root, x, y);
    if (result != FVM_OK || !now || now % 100 || now == allocation_at)
    {
        return result;
    }
    allocation_at = now;
    result = fvm_gc_threshold(context, &threshold);
    if (result != FVM_OK || threshold > 100000UL)
    {
        return FVM_ERROR;
    }
    for (i = 0; i <= threshold; ++i)
    {
        if (fvm_object_create(context, &temporary) != FVM_OK)
        {
            return FVM_ERROR;
        }
    }
    return FVM_OK;
}


/* [GC:] Observe heap detachment at the player's real background GC safe point. */
static FVM_Result event_gc_step(FVM_Context *context, int *more)
{
    FVM_GCBackgroundStats before, after;
    FVM_Result result;
    fvm_gc_background_stats(context, &before);
    result = fvm_gc_background_step(context, more);
    fvm_gc_background_stats(context, &after);
    fprintf(stderr, "EVENT_GC ms=%.0f reclaimed=%lu\n", milliseconds, after.detached - before.detached);
    return result;
}
