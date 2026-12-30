/* Copyright (c) 2026 bhgv
 * EN: Translate focused SDL pointer, committed text and touch into DVI1.
 * RU: Преобразовать указатель, подтверждённый текст и касания SDL в DVI1.
 */
#include "input_sdl_internal.h"
#include <limits.h>
#include <string.h>


/* EN: Convert known finite coordinate/delta to signed Q24.8, no overflow.
 * RU: Преобразовать координату/дельту в знаковый Q24.8 без переполнения. */
static int fixed(double value, int32_t *out)
{
    value *= STYXRPC_INPUT_SCALE;
    if (!(value >= INT32_MIN && value <= INT32_MAX))
    {
        return 0;
    }
    *out = (int32_t)value;
    return 1;
}


/* EN: Convert native window-unit point through explicit viewport. Preserve
 * out-of-stage signed positions, including letterbox and captured drags.
 * RU: Преобразовать точку окна через явную область вывода; сохранить
 * знаковые координаты за сценой при letterbox и захваченном drag. */
static int position(const DvmSdlInput *source, const DvmSdlInputView *view,
    double x, double y, StyxRpcInputEvent *out)
{
    return view && view->window_width > 0 && view->window_height > 0 &&
        view->width > 0 && view->height > 0 &&
        fixed((x - view->x) * source->width / view->width, &out->x) &&
        fixed((y - view->y) * source->height / view->height, &out->y);
}


/* EN: True if a primary touch owns the emulated primary mouse lane.
 * RU: Истина, если основное касание владеет эмулируемой основной мышью. */
static int primary_touch(const DvmSdlInput *source)
{
    for (unsigned i = 0; i < source->contacts; ++i)
    {
        if (source->touch[i].active && source->touch[i].primary)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Track balanced real button transitions; never emit SDL touch-mouse
 * duplicates or overlap a primary touch press with physical primary.
 * RU: Отследить парные реальные кнопки; исключить дубли SDL touch-mouse
 * и одновременное основное нажатие мыши/касания. */
static int button(DvmSdlInput *source, const SDL_MouseButtonEvent *event,
    const DvmSdlInputView *view, StyxRpcInputEvent *out)
{
    unsigned code = event->button == SDL_BUTTON_LEFT ? STYXRPC_INPUT_PRIMARY :
        event->button == SDL_BUTTON_MIDDLE ? STYXRPC_INPUT_MIDDLE :
        event->button == SDL_BUTTON_RIGHT ? STYXRPC_INPUT_SECONDARY : 0U;
    int down = event->type == SDL_MOUSEBUTTONDOWN;
    if (!code || event->which == SDL_TOUCH_MOUSEID || source->buttons[code] == down ||
        (code == STYXRPC_INPUT_PRIMARY && primary_touch(source)))
    {
        return 0;
    }
    if (!position(source, view, event->x, event->y, out))
    {
        return -1;
    }
    source->buttons[code] = (unsigned char)down;
    source->x = out->x;
    source->y = out->y;
    if (code == STYXRPC_INPUT_SECONDARY && down)
    {
        return 0;
    }
    out->kind = STYXRPC_INPUT_POINTER;
    out->code = code;
    out->phase = down ? 2U : 3U;
    return 1;
}


/* EN: Signed vertical SDL preciseY, honoring FLIPPED; horizontal not in DVI1.
 * RU: Знаковая вертикаль preciseY с FLIPPED; горизонтали в DVI1 нет. */
static int wheel(DvmSdlInput *source, const SDL_MouseWheelEvent *event,
    const DvmSdlInputView *view, StyxRpcInputEvent *out)
{
    if (event->which == SDL_TOUCH_MOUSEID)
    {
        return 0;
    }
    double delta = event->preciseY;
    if (event->direction == SDL_MOUSEWHEEL_FLIPPED)
    {
        delta = -delta;
    }
    delta = delta * STYXRPC_INPUT_SCALE + source->wheel_fraction;
    if (!(delta >= INT32_MIN && delta <= INT32_MAX) ||
        !position(source, view, event->mouseX, event->mouseY, out))
    {
        return -1;
    }
    out->value = (int32_t)delta;
    source->wheel_fraction = delta - out->value;
    if (!out->value)
    {
        return 0;
    }
    out->kind = STYXRPC_INPUT_WHEEL;
    source->x = out->x;
    source->y = out->y;
    return 1;
}


/* EN: Find exact full-width contact pair, free slot and any active contact.
 * RU: Найти точную пару ID, свободный слот и наличие активного контакта. */
static int slot(DvmSdlInput *source, const SDL_TouchFingerEvent *event, int *free_slot, int *active)
{
    *free_slot = -1;
    *active = 0;
    int selected = -1;
    for (unsigned i = 0; i < source->contacts; ++i)
    {
        DvmSdlContact *contact = &source->touch[i];
        if (contact->active)
        {
            *active = 1;
            if (contact->device == event->touchId && contact->finger == event->fingerId)
            {
                selected = (int)i;
            }
        }
        else if (*free_slot < 0)
        {
            *free_slot = (int)i;
        }
    }
    return selected;
}


/* EN: Normalize touch IDs and coordinates; missing size is zero; pressure
 * unavailable outside [0,1]. Exceeding declared contact bound retires fid.
 * RU: Нормализовать ID/координаты касания; размер неизвестен — ноль,
 * давление вне [0,1] неизвестно. Превышение числа контактов отзывает fid. */
static int touch(DvmSdlInput *source, const SDL_TouchFingerEvent *event,
    const DvmSdlInputView *view, StyxRpcInputEvent *out)
{
    if (!source->contacts || event->touchId == SDL_MOUSE_TOUCHID)
    {
        return 0;
    }
    int free_slot, active;
    int selected = slot(source, event, &free_slot, &active);
    int begin = event->type == SDL_FINGERDOWN;
    if ((begin && selected >= 0) || (!begin && selected < 0))
    {
        return 0;
    }
    if (begin && free_slot < 0)
    {
        return -1;
    }
    if (!view || !(event->x >= 0.0f && event->x <= 1.0f && event->y >= 0.0f && event->y <= 1.0f) ||
        !position(source, view, (double)event->x * view->window_width,
            (double)event->y * view->window_height, out))
    {
        return -1;
    }
    if (begin)
    {
        selected = free_slot;
        DvmSdlContact *contact = &source->touch[selected];
        contact->device = event->touchId;
        contact->finger = event->fingerId;
        contact->active = 1;
        contact->primary = !active && !source->buttons[STYXRPC_INPUT_PRIMARY];
    }
    DvmSdlContact *contact = &source->touch[selected];
    out->kind = STYXRPC_INPUT_TOUCH;
    out->phase = begin ? 1U : event->type == SDL_FINGERMOTION ? 2U : 3U;
    out->code = (uint32_t)selected + 1U;
    out->flags = contact->primary ? STYXRPC_INPUT_PRIMARY : 0U;
    out->value = event->pressure >= 0.0f && event->pressure <= 1.0f ?
        (int32_t)(event->pressure * STYXRPC_INPUT_PRESSURE_MAX) : STYXRPC_INPUT_PRESSURE_UNKNOWN;
    if (contact->primary)
    {
        source->x = out->x;
        source->y = out->y;
    }
    if (event->type == SDL_FINGERUP)
    {
        contact->active = 0;
    }
    return 1;
}


/* EN: Copy one NUL-terminated committed packet, not preedit or clipboard.
 * Encoder independently rejects invalid UTF-8. Missing NUL is terminal.
 * RU: Скопировать один подтверждённый NUL-пакет, не preedit/clipboard.
 * Кодек проверяет UTF-8. Отсутствие NUL — терминальная ошибка. */
static int text_input(const SDL_TextInputEvent *event, StyxRpcInputEvent *out)
{
    const char *end = memchr(event->text, 0, sizeof(event->text));
    if (!end)
    {
        return -1;
    }
    if (end == event->text)
    {
        return 0;
    }
    out->kind = STYXRPC_INPUT_TEXT;
    out->length = (unsigned)(end - event->text);
    if (out->length > sizeof(out->text))
    {
        return -1;
    }
    memcpy(out->text, event->text, out->length);
    return 1;
}


/* EN/RU: Contract in input_sdl_internal.h. / Контракт в input_sdl_internal.h. */
int dvm_sdl_input_map(DvmSdlInput *source, const SDL_Event *event, const DvmSdlInputView *view,
    StyxRpcInputEvent *out)
{
    switch (event->type)
    {
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        return event->key.windowID == source->window ? dvm_sdl_input_key(source, &event->key, out) : 0;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        return event->button.windowID == source->window ? button(source, &event->button, view, out) : 0;
    case SDL_MOUSEMOTION:
        if (event->motion.windowID != source->window || event->motion.which == SDL_TOUCH_MOUSEID ||
            primary_touch(source))
        {
            return 0;
        }
        if (!position(source, view, event->motion.x, event->motion.y, out))
        {
            return -1;
        }
        source->x = out->x;
        source->y = out->y;
        out->kind = STYXRPC_INPUT_POINTER;
        out->phase = 1;
        out->code = STYXRPC_INPUT_PRIMARY;
        return 1;
    case SDL_MOUSEWHEEL:
        return event->wheel.windowID == source->window ? wheel(source, &event->wheel, view, out) : 0;
    case SDL_TEXTINPUT:
        return event->text.windowID == source->window ? text_input(&event->text, out) : 0;
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP:
        return event->tfinger.windowID == source->window ? touch(source, &event->tfinger, view, out) : 0;
    default:
        return 0;
    }
}
