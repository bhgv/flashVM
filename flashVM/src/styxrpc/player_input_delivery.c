/* Copyright (c) 2026 bhgv
 * EN: Map verified normalized input to existing owner-thread VM APIs.
 * RU: Сопоставление проверенного ввода прежним API VM в потоке владельца.
 */
#define _POSIX_C_SOURCE 200809L
#include "player_input.h"
#include "flashvm/input.h"
#include "flashvm/input_queue.h"
#include "flashvm/mouse.h"
#include "flashvm/touch.h"
#include "flashvm/execution.h"
#include "flashvm/movieclip.h"
#include "flashvm/clip_actions.h"
#include "../avm2/stage_pointer_input.h"
#include <math.h>
#include <string.h>


/* EN: Publish keys and the native clip/Key path without duplicate focus delivery.
 * Ignore an orphan up after re-admission; repeat downs preserve ordering.
 * RU: Доставить ввод Key/ClipActions без двойного вызова focus.
 * Игнорировать старое отпускание после нового допуска; повторы сохранять. */
static FVM_Result key(FVM_Context *context, FVM_Object *root, FVM_PairedInputDelivery *state,
    const StyxRpcInputEvent *event, double x, double y)
{
    FVM_KeyboardState *keys = &state->keyboard;
    FVM_Result result;
    unsigned selector = 0;
    int pressed = event->phase != 0;
    if (!pressed && !keys->down[event->code])
    {
        return FVM_OK;
    }
    keys->struct_size = sizeof(*keys);
    keys->down[event->code] = (unsigned char)pressed;
    if (pressed)
    {
        keys->last_code = event->code;
    }
    keys->last_ascii = (unsigned)event->value;
    keys->caps_lock = (event->flags & STYXRPC_INPUT_CAPS) != 0;
    keys->num_lock = (event->flags & STYXRPC_INPUT_NUM) != 0;
    result = state->ignore_key_pointer ? FVM_OK : fvm_input_set_pointer(context, x, y);
    if (result == FVM_OK)
    {
        result = root ? fvm_input_dispatch_key_listeners(context, keys, pressed) :
            fvm_input_dispatch_keyboard(context, keys, pressed);
    }
    if (result == FVM_OK && root)
    {
        result = fvm_movieclip_dispatch_input(context, root, pressed ?
            FVM_CLIP_EVENT_KEY_DOWN : FVM_CLIP_EVENT_KEY_UP);
        if (result == FVM_OK && pressed)
        {
            result = fvm_input_clip_key_code(keys, pressed, &selector);
            if (result == FVM_OK && selector != FVM_CLIP_KEY_NONE)
            {
                result = fvm_movieclip_dispatch_key_press(context, root, selector);
            }
        }
    }
    return result;
}


/* EN: Deliver primary pointer using the same Stage/ClipActions rule as SDL.
 * Ignore orphan up or duplicate down instead of creating unintended clicks.
 * RU: Основная мышь по тому же правилу Stage/ClipActions, что SDL.
 * Игнорировать старое отпускание/повторное нажатие без ложных щелчков. */
static FVM_Result primary(FVM_Context *context, FVM_Object *root, FVM_PairedInputDelivery *state,
    FVM_MouseEventType phase, double x, double y)
{
    FVM_Result result;
    unsigned long clip_event;
    if ((phase == FVM_MOUSE_EVENT_UP && !state->primary) ||
        (phase == FVM_MOUSE_EVENT_DOWN && state->primary))
    {
        return FVM_OK;
    }
    if (phase != FVM_MOUSE_EVENT_MOVE)
    {
        state->primary = phase == FVM_MOUSE_EVENT_DOWN;
    }
    result = fvm_input_dispatch_mouse(context, phase, x, y);
    if (result == FVM_OK && root && !fvm_stage_pointer_input_enabled(context, root))
    {
        clip_event = phase == FVM_MOUSE_EVENT_MOVE ? FVM_CLIP_EVENT_MOUSE_MOVE :
            phase == FVM_MOUSE_EVENT_DOWN ? FVM_CLIP_EVENT_MOUSE_DOWN : FVM_CLIP_EVENT_MOUSE_UP;
        result = fvm_movieclip_dispatch_input(context, root, clip_event);
    }
    return result;
}


/* EN: Middle button has its own transition state; secondary is an explicit click.
 * RU: Средняя кнопка имеет независимое состояние; правая — явный щелчок. */
static FVM_Result pointer(FVM_Context *context, FVM_Object *root, FVM_PairedInputDelivery *state,
    const StyxRpcInputEvent *event, double x, double y)
{
    if (event->code == STYXRPC_INPUT_SECONDARY)
    {
        return fvm_input_dispatch_secondary_click(context, x, y);
    }
    if (event->code == STYXRPC_INPUT_MIDDLE)
    {
        int down = event->phase == FVM_MOUSE_EVENT_DOWN;
        if (down == state->middle)
        {
            return FVM_OK;
        }
        state->middle = down;
        return fvm_input_dispatch_middle_pointer(context, (FVM_MouseEventType)event->phase, x, y);
    }
    /* EN: A physical transition must not release a touch-owned press.
     * RU: Физическое событие не должно отпускать нажатие касания. */
    return state->emulated_primary ? FVM_OK :
        primary(context, root, state, (FVM_MouseEventType)event->phase, x, y);
}


/* EN: Translate contact sensor units; unavailable pressure becomes NaN.
 * RU: Преобразовать единицы датчиков; неизвестное давление становится NaN. */
static FVM_Result raw_touch(FVM_Context *context, const StyxRpcInputEvent *event, double x, double y)
{
    FVM_TouchSample sample;
    sample.struct_size = sizeof(sample);
    sample.point_id = (long)event->code;
    sample.primary = event->flags == STYXRPC_INPUT_PRIMARY;
    sample.stage_x = x;
    sample.stage_y = y;
    sample.size_x = event->size_x / STYXRPC_INPUT_SCALE;
    sample.size_y = event->size_y / STYXRPC_INPUT_SCALE;
    sample.pressure = event->value == STYXRPC_INPUT_PRESSURE_UNKNOWN ? NAN :
        (double)event->value / STYXRPC_INPUT_PRESSURE_MAX;
    return fvm_input_dispatch_touch(context, (FVM_TouchPhase)event->phase, &sample);
}


/* EN: Keep the mode selected at begin. Track contact ID/primary, ignore
 * orphan transitions and over-capacity starts; no implicit multi-finger
 * gestures. Raw TouchEvent in TOUCH_POINT, otherwise primary mouse.
 * RU: Сохранять режим начала. Отслеживать ID/primary, игнорировать сиротские
 * переходы и превышение числа контактов; без неявного распознавания жестов.
 * В TOUCH_POINT — TouchEvent, иначе эмуляция основной мыши. */
static FVM_Result touch(FVM_Context *context, FVM_Object *root, FVM_PairedInputDelivery *state,
    const StyxRpcInputEvent *event, double x, double y)
{
    FVM_PairedInputContact *contact = NULL, *free_slot = NULL;
    FVM_MultitouchMode mode;
    FVM_Result result;
    unsigned i;
    if (event->phase == FVM_TOUCH_EVENT_TAP)
    {
        result = fvm_input_get_multitouch_mode(context, &mode);
        if (result == FVM_OK && mode == FVM_MULTITOUCH_MODE_TOUCH_POINT)
        {
            result = raw_touch(context, event, x, y);
        }
        return result == FVM_UNSUPPORTED || result == FVM_NOT_FOUND ? FVM_OK : result;
    }
    for (i = 0; i < state->contacts; ++i)
    {
        FVM_PairedInputContact *slot = &state->touches[i];
        if (slot->active && slot->id == event->code)
        {
            contact = slot;
        }
        else if (!slot->active && !free_slot)
        {
            free_slot = slot;
        }
        else if (event->phase == FVM_TOUCH_EVENT_BEGIN && slot->active &&
            slot->primary && event->flags == STYXRPC_INPUT_PRIMARY)
        {
            return FVM_OK;
        }
    }
    if (event->phase == FVM_TOUCH_EVENT_BEGIN)
    {
        if (contact || !free_slot)
        {
            return FVM_OK;
        }
        result = fvm_input_get_multitouch_mode(context, &mode);
        if (result != FVM_OK)
        {
            return result;
        }
        contact = free_slot;
        contact->active = 1;
        contact->id = event->code;
        contact->primary = event->flags == STYXRPC_INPUT_PRIMARY;
        contact->touch_mode = mode == FVM_MULTITOUCH_MODE_TOUCH_POINT;
        contact->emulated = 0;
    }
    if (!contact || contact->primary != (event->flags == STYXRPC_INPUT_PRIMARY))
    {
        return FVM_OK;
    }
    if (event->phase == FVM_TOUCH_EVENT_END)
    {
        contact->active = 0;
    }
    if (contact->touch_mode)
    {
        result = raw_touch(context, event, x, y);
        if (result == FVM_NOT_FOUND)
        {
            return FVM_OK;
        }
        if (result != FVM_UNSUPPORTED)
        {
            return result;
        }
        if (event->phase != FVM_TOUCH_EVENT_BEGIN)
        {
            return FVM_OK;
        }
        contact->touch_mode = 0;
    }
    /* EN: Bind emulation to the observed begin, never promote a contact
     * later or release a primary press owned by a different device.
     * RU: Привязать эмуляцию к begin, не повышать контакт позже и не
     * отпускать нажатие, принадлежащее другому устройству. */
    if (event->phase == FVM_TOUCH_EVENT_BEGIN)
    {
        contact->emulated = contact->primary && !state->primary;
        if (contact->emulated)
        {
            state->emulated_primary = 1;
        }
    }
    if (!contact->emulated)
    {
        return FVM_OK;
    }
    if (event->phase == FVM_TOUCH_EVENT_END)
    {
        state->emulated_primary = 0;
        contact->emulated = 0;
    }
    return primary(context, root, state,
        event->phase == FVM_TOUCH_EVENT_BEGIN ? FVM_MOUSE_EVENT_DOWN :
        event->phase == FVM_TOUCH_EVENT_MOVE ? FVM_MOUSE_EVENT_MOVE : FVM_MOUSE_EVENT_UP, x, y);
}


/* EN: Retire every held pointer/contact on RESET or withdrawal. Notify Stage
 * listeners once, without fabricating mouseUp, click or touchEnd.
 * RU: Отозвать все удержанные кнопки/контакты при RESET. Сообщить Stage
 * один раз, не создавая искусственных mouseUp, click или touchEnd. */
static FVM_Result clear(FVM_Context *context, FVM_PairedInputDelivery *state, int cancel_local)
{
    int held = cancel_local || state->primary || state->middle;
    unsigned contacts = state->contacts;
    int ignore_key_pointer = state->ignore_key_pointer;
    unsigned i;
    FVM_Result result;
    for (i = 0; i < contacts; ++i)
    {
        if (state->touches[i].active && state->touches[i].touch_mode)
        {
            held = 1;
        }
    }
    memset(state, 0, sizeof(*state));
    state->contacts = contacts;
    state->ignore_key_pointer = ignore_key_pointer;
    result = fvm_input_reset_keyboard(context);
    if (result == FVM_OK)
    {
        result = fvm_input_clear_queue(context);
    }
    if (result == FVM_OK && held)
    {
        result = fvm_input_cancel_primary_pointer(context);
    }
    if (result == FVM_OK)
    {
        result = fvm_exec_drag_end(context);
    }
    return result;
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
FVM_Result fvm_paired_input_reset(FVM_Context *context, FVM_PairedInputDelivery *state)
{
    FVM_Result result = clear(context, state, 0);
    state->contacts = 0;
    return result == FVM_OK ? fvm_input_set_max_touch_points(context, 0) : result;
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
FVM_Result fvm_paired_input_reset_local(FVM_Context *context, FVM_PairedInputDelivery *state)
{
    FVM_Result result = fvm_input_dispatch_composition(context, FVM_TEXT_COMPOSITION_CANCEL, NULL, 0);
    if (result == FVM_OK)
    {
        result = clear(context, state, 1);
    }
    state->contacts = 0;
    return result == FVM_OK ? fvm_input_set_max_touch_points(context, 0) : result;
}


/* EN/RU: Contract in player_input.h. / Контракт в player_input.h. */
FVM_Result fvm_paired_input_deliver(FVM_Context *context, FVM_Object *root,
    FVM_PairedInputDelivery *state, const StyxRpcInputEvent *event)
{
    double x = event->x / STYXRPC_INPUT_SCALE;
    double y = event->y / STYXRPC_INPUT_SCALE;
    switch (event->kind)
    {
    case STYXRPC_INPUT_KEY:
        return key(context, root, state, event, x, y);
    case STYXRPC_INPUT_POINTER:
        return pointer(context, root, state, event, x, y);
    case STYXRPC_INPUT_WHEEL:
        return fvm_input_dispatch_mouse_wheel(context, event->value / STYXRPC_INPUT_SCALE, x, y);
    case STYXRPC_INPUT_TEXT:
        return fvm_input_dispatch_text(context, (const char *)event->text, event->length);
    case STYXRPC_INPUT_TOUCH:
        return state->contacts ? touch(context, root, state, event, x, y) : FVM_OK;
    case STYXRPC_INPUT_RESET:
        return clear(context, state, 0);
    default:
        return FVM_INVALID_ARGUMENT;
    }
}
