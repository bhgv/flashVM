/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep a borrowed native window and confirmed fullscreen state on the active AS3 Stage.
 * RU: Хранить заимствованное окно и подтверждённый полноэкранный режим на текущем Stage AS3.
 */
#include "stage_fullscreen.hpp"
#include "stage.hpp"
#include "abc_ids.h"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "payload_events.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/connection/connections.hpp"
#include "../standard/geometry_support.hpp"
#include "../standard/movieclip_constants.h"
#include "flashvm/stage.h"
#include "flashvm/stage_fullscreen.h"
#include <cmath>
#include <new>

namespace fvm_avm2
{
struct FullscreenState
{
    FVM_StageFullscreenHost host;        /* Optional borrowed adapter, called on the owner thread. */
    void *userdata;                      /* Host lifetime extends through the final explicit call. */
    FVM_StageFullscreenDisplay display;  /* Last confirmed monitor and native mode. */
    FVM_StageFullscreenView view;        /* Configured source rectangle even while windowed. */
    bool gesture;                        /* Current input handler can request entry. */
    bool busy;                           /* Disallow mode changes during delivery or native window calls. */
    bool announced;                      /* Last fullscreen mode delivered at the presentation boundary. */
};

namespace
{
using namespace fvm_movieclip_storage;
const unsigned int FullscreenDenied = 2152; /* Request was denied or made outside valid input delivery. */
const unsigned int DifferentSandbox = 2121; /* Setter or state query from outside the document sandbox. */
const unsigned int InvalidState = 2008;     /* Invalid StageDisplayState selector. */


/* EN: Release the Stage's native record without calling the host during GC.
 * RU: Освободить нативную запись Stage без вызова хоста при сборке мусора. */
void release_fullscreen(void *native)
{
    delete static_cast<FullscreenState *>(native);
}


/* [GC:] EN: Get the Stage-owned record, allocating it only when a binding or rectangle needs it.
 * RU: Получить запись Stage, создавая её только для привязки окна или прямоугольника. */
FullscreenState *state_for(FVM_Object &stage, bool create)
{
    if (!stage.resource && create)
    {
        stage.resource = new FullscreenState();
        stage.release_resource = release_fullscreen;
    }
    return stage.release_resource == release_fullscreen ? static_cast<FullscreenState *>(stage.resource) : 0;
}


/* EN: Restrict the active document's window policy to its own sandbox.
 * RU: Ограничить политику окна областью безопасности текущего документа. */
bool permitted(FVM_Object &stage, FVM_Object *caller)
{
    FVM_Object *root = stage_document(stage);
    return root && (!caller || caller == root ||
        fvm_connections::same_origin(fvm_connections::origin(stage.owner, caller),
                                     fvm_connections::origin(stage.owner, root)));
}


/* EN: Mark one native request or event delivery without holding a lock across the callback.
 * RU: Отметить один нативный запрос или доставку события без удержания замка. */
class FullscreenDelivery
{
    FullscreenState &state_; /* State borrowed until callback return. */

  public:


    /* EN: Enter dispatch with state rooted by the caller.
     * RU: Начать доставку при удерживаемой вызывающей стороной записи. */
    explicit FullscreenDelivery(FullscreenState &state) : state_(state)
    {
        state_.busy = true;
    }


    /* EN: Release the dispatch guard. / RU: Снять защиту от повторного входа. */
    ~FullscreenDelivery()
    {
        state_.busy = false;
    }
};


/* EN: Accept only a confirmed mode and consistent display geometry from the host.
 * RU: Принять от хоста только подтверждённый режим и согласованные размеры экрана. */
FVM_Result update_native(FVM_Object &stage, FullscreenState &state, unsigned int operation)
{
    if (!state.host || state.busy)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_StageFullscreenDisplay next = {};
    FullscreenDelivery delivery(state);
    const FVM_Result result = state.host(operation, &next, state.userdata);
    if (result != FVM_OK)
    {
        return result;
    }
    if ((next.active != 0 && next.active != 1) || !next.width || !next.height ||
        (operation != FVM_STAGE_FULLSCREEN_QUERY && next.active != (operation == FVM_STAGE_FULLSCREEN_ENTER)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool changed = next.active != state.display.active;
    state.display = next;
    return changed ? fvm_stage_request_update(stage.owner) : FVM_OK;
}


/* [GC:] EN: Create a detached Rectangle containing the configured source coordinates.
 * RU: Создать отдельный Rectangle с заданными исходными координатами. */
FVM_Result copy_source(FVM_Context *context, const FullscreenState *state, FVM_Value &out)
{
    out = object(0);
    if (!state || !state->view.cropped)
    {
        return FVM_OK;
    }
    const FVM_Value args[] = {number(state->view.x), number(state->view.y),
        number(state->view.width), number(state->view.height)};
    FVM_Object *value = 0;
    const FVM_Result result = fvm_construct(context, "flash.geom.Rectangle", sizeof(args) / sizeof(*args), args, &value);
    out = object(value);
    return result;
}


/* [GC:] EN: Snapshot a finite positive rectangle before it can affect the native window.
 * RU: Скопировать конечный положительный прямоугольник до применения к окну. */
FVM_Result save_source(FVM_Object &stage, FVM_Value value)
{
    FVM_Context *context = stage.owner;
    FVM_Result result = coerce(context, value, RectangleType);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_StageFullscreenView next = {};
    if (value.type != FVM_VALUE_NULL)
    {
        FVM_ObjectRootScope retained(context, value.object);
        const char *const fields[] = {"x", "y", "width", "height"};
        double rect[4];
        result = fvm_geometry_detail::numbers(context, value.object, fields, sizeof(rect) / sizeof(*rect), rect);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < sizeof(rect) / sizeof(*rect); ++i)
        {
            if (!(std::fabs(rect[i]) <= FVM_MOVIECLIP_MAX_DRAW_COORDINATE))
            {
                return raise_error(context, NativeArgumentError, "Invalid fullScreenSourceRect", 2004);
            }
        }
        if (rect[2] < 1 || rect[3] < 1)
        {
            return raise_error(context, NativeArgumentError, "Source rectangle must cover at least one pixel", 2004);
        }
        next.cropped = 1;
        next.x = rect[0];
        next.y = rect[1];
        next.width = rect[2];
        next.height = rect[3];
    }
    FullscreenState *state = state_for(stage, true);
    if (state->display.active || state->busy)
    {
        return raise_error(context, NativeSecurityError, "Cannot change the fullscreen crop", FullscreenDenied);
    }
    state->view = next;
    return FVM_OK;
}


/* EN: Host configuration calls must run between script invocations.
 * RU: Хост настраивает окно между вызовами сценариев. */
bool host_boundary(FVM_Context *context)
{
    return context && !context->destroying && !context->gc_collecting &&
        !context->gc_releasing && !context->script_depth && !context->avm2_running && !context->swf_advancing;
}
}


/* [GC:] EN/RU: See stage_fullscreen.hpp. / См. stage_fullscreen.hpp. */
FullscreenGesture::FullscreenGesture(FVM_Object &stage, bool enabled)
    : state_(enabled ? state_for(stage, false) : 0), previous_(false)
{
    if (state_)
    {
        previous_ = state_->gesture;
        state_->gesture = true;
    }
}


/* [GC:] EN/RU: See stage_fullscreen.hpp. / См. stage_fullscreen.hpp. */
FullscreenGesture::~FullscreenGesture()
{
    if (state_)
    {
        state_->gesture = previous_;
    }
}


/* [GC:] EN/RU: See stage_fullscreen.hpp. / См. stage_fullscreen.hpp. */
FVM_Result read_fullscreen(FVM_Object &stage, FVM_Object *caller, const FVM_Value &name, FVM_Value &out)
{
    const FullscreenState *state = state_for(stage, false);
    if (load_name(name, "displayState"))
    {
        if (!permitted(stage, caller))
        {
            return raise_error(stage.owner, NativeSecurityError, "Stage is in a different sandbox", DifferentSandbox);
        }
        return fvm_value_string(&out, state && state->display.active ? "fullScreen" : "normal");
    }
    if (load_name(name, "fullScreenSourceRect"))
    {
        return copy_source(stage.owner, state, out);
    }
    const bool horizontal = load_name(name, "fullScreenWidth");
    if (horizontal || load_name(name, "fullScreenHeight"))
    {
        out = number(state && state->host ? (horizontal ? state->display.width : state->display.height) :
            (horizontal ? stage.owner->stage_view_width : stage.owner->stage_view_height));
        return FVM_OK;
    }
    return FVM_NOT_FOUND;
}


/* [GC:] EN/RU: See stage_fullscreen.hpp. / См. stage_fullscreen.hpp. */
FVM_Result write_fullscreen(FVM_Object &stage, FVM_Object *caller, const FVM_Value &name, FVM_Value value)
{
    const bool mode = load_name(name, "displayState");
    if (!mode && !load_name(name, "fullScreenSourceRect"))
    {
        return FVM_NOT_FOUND;
    }
    FVM_Context *context = stage.owner;
    if (!permitted(stage, caller))
    {
        return raise_error(context, NativeSecurityError, "Stage is in a different sandbox", DifferentSandbox);
    }
    if (!mode)
    {
        return save_source(stage, value);
    }
    const FVM_Result converted = coerce(context, value, StringType);
    if (converted != FVM_OK)
    {
        return converted;
    }
    const bool entering = load_name(value, "fullScreen");
    if (!entering && !load_name(value, "normal"))
    {
        return raise_error(context, NativeArgumentError, "Invalid Stage display state", InvalidState);
    }
    FullscreenState *state = state_for(stage, false);
    if (state && state->busy)
    {
        return raise_error(context, NativeSecurityError, "Fullscreen change during dispatch", FullscreenDenied);
    }
    if (entering == (state && state->display.active))
    {
        return FVM_OK;
    }
    const FVM_Result result = !state || (entering && !state->gesture) ? FVM_UNSUPPORTED :
        update_native(stage, *state, entering ? FVM_STAGE_FULLSCREEN_ENTER : FVM_STAGE_FULLSCREEN_LEAVE);
    return result == FVM_OK || result == FVM_OUT_OF_MEMORY ? result :
        raise_error(context, NativeSecurityError, "Full screen mode is not allowed", FullscreenDenied);
}


/* [GC:] EN/RU: See stage_fullscreen.hpp. / См. stage_fullscreen.hpp. */
FVM_Result fullscreen_event(FVM_Object &stage, FVM_ExecutionWorkScope &work)
{
    FullscreenState *state = state_for(stage, false);
    if (!state || state->announced == (state->display.active != 0))
    {
        return FVM_OK;
    }
    FVM_Object *table = 0;
    FVM_Result result = event_table(stage, false, table);
    FVM_Value name;
    fvm_value_string(&name, "fullScreen");
    if (result != FVM_OK || !has_listener(table, name))
    {
        state->announced = state->display.active != 0;
        return result;
    }
    FVM_Object *event = 0;
    result = new_event(stage.owner, name, LoadUnknown, 0, event);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(stage.owner, event);
    FVM_Value args[4];
    fvm_value_boolean(&args[3], state->display.active);
    result = init_payload_event(*event, NativeFullScreenEvent, sizeof(args) / sizeof(*args), args);
    if (result != FVM_OK)
    {
        return result;
    }
    state->announced = state->display.active != 0;
    FullscreenDelivery delivery(*state);
    event->indexed[EventTarget] = object(&stage);
    result = event_phase(stage, *event, FVM_AVM2_EVENT_AT_TARGET, work);
    event->indexed[EventCurrent] = object(0);
    return result;
}
}


/* [GC:] EN/RU: See flashvm/stage_fullscreen.h. / См. flashvm/stage_fullscreen.h. */
extern "C" FVM_Result fvm_stage_set_fullscreen_host(FVM_Context *context, FVM_StageFullscreenHost host, void *userdata)
{
    using namespace fvm_avm2;
    if (!host_boundary(context) || (!host && userdata))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!context->swf_is_avm2)
    {
        return FVM_OK;
    }
    try
    {
        FVM_Object *stage = 0;
        const FVM_Result result = main_stage(context, host != 0, stage);
        if (result != FVM_OK || !stage)
        {
            return result;
        }
        FullscreenState *state = state_for(*stage, host != 0);
        if (!state || (state->host == host && state->userdata == userdata))
        {
            return FVM_OK;
        }
        if (state->display.active)
        {
            const FVM_Result left = update_native(*stage, *state, FVM_STAGE_FULLSCREEN_LEAVE);
            if (left != FVM_OK)
            {
                return left;
            }
        }
        state->host = host;
        state->userdata = userdata;
        state->display.width = state->display.height = 0;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN/RU: See flashvm/stage_fullscreen.h. / См. flashvm/stage_fullscreen.h. */
extern "C" FVM_Result fvm_stage_sync_fullscreen(FVM_Context *context, FVM_StageFullscreenView *view)
{
    using namespace fvm_avm2;
    if (!host_boundary(context) || !view)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_StageFullscreenView none = {};
    *view = none;
    try
    {
        FVM_Object *stage = 0;
        const FVM_Result found = context->swf_is_avm2 ? main_stage(context, false, stage) : FVM_OK;
        FullscreenState *state = stage ? state_for(*stage, false) : 0;
        if (found != FVM_OK || !state || !state->host)
        {
            return found;
        }
        const FVM_Result result = update_native(*stage, *state, FVM_STAGE_FULLSCREEN_QUERY);
        if (result != FVM_OK && result != FVM_UNSUPPORTED)
        {
            return result;
        }
        if (state->display.active)
        {
            *view = state->view;
            view->active = state->display.active;
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
