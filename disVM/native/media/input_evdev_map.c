/* Copyright (c) 2026 bhgv
 * EN: Normalize complete evdev reports and aggregate held transitions.
 * RU: Нормализация отчётов evdev, агрегирование удерживаемых переходов.
 */
#include "input_evdev_internal.h"
#include <limits.h>
#include <string.h>


/* EN/RU: Contract in input_evdev_internal.h. / Контракт в input_evdev_internal.h. */
void dvm_evdev_mapper_init(DvmEvdevMapper *mapper, unsigned count, unsigned width, unsigned height)
{
    memset(mapper, 0, sizeof(*mapper));
    mapper->count = count;
    mapper->max_x = (int32_t)((width - 1U) * 256U);
    mapper->max_y = (int32_t)((height - 1U) * 256U);
    mapper->x = mapper->max_x / 2;
    mapper->y = mapper->max_y / 2;
}


/* EN: Initialize a DVI1 pointer/key record with the last committed position.
 * RU: Инициализировать запись указателя/клавиши последней позицией. */
static void base(const DvmEvdevMapper *mapper, StyxRpcInputEvent *event, unsigned kind)
{
    memset(event, 0, sizeof(*event));
    event->kind = kind;
    event->x = mapper->x;
    event->y = mapper->y;
}


/* EN: Accumulate relative counts in 1/256-pixel units without overflow.
 * RU: Накопить относительные отсчёты в 1/256 пикселя без переполнения. */
static int accumulate(int64_t *delta, int value)
{
    int64_t step = (int64_t)value * 256;
    if ((step > 0 && *delta > INT64_MAX - step) || (step < 0 && *delta < INT64_MIN - step))
    {
        return 0;
    }
    *delta += step;
    return 1;
}


/* EN: Clamp one axis at scene edges, avoiding intermediate signed overflow.
 * RU: Ограничить ось границами сцены без промежуточного переполнения. */
static int32_t clamp(int32_t position, int32_t maximum, int64_t delta)
{
    if (delta > (int64_t)maximum - position)
    {
        return maximum;
    }
    if (delta < -(int64_t)position)
    {
        return 0;
    }
    return (int32_t)(position + delta);
}


/* EN: Commit paired axes at report boundary or before a transition. Return
 * one MOVE if the visible position changed, otherwise zero.
 * RU: Применить обе оси на границе отчёта или перед переходом. Вернуть MOVE,
 * если видимая позиция изменилась, иначе 0. */
static int motion(DvmEvdevMapper *mapper, DvmEvdevSource *source, StyxRpcInputEvent *event)
{
    int32_t x = clamp(mapper->x, mapper->max_x, source->dx);
    int32_t y = clamp(mapper->y, mapper->max_y, source->dy);
    source->dx = 0;
    source->dy = 0;
    if (x == mapper->x && y == mapper->y)
    {
        return 0;
    }
    mapper->x = x;
    mapper->y = y;
    base(mapper, event, STYXRPC_INPUT_POINTER);
    event->code = STYXRPC_INPUT_PRIMARY;
    event->phase = 1;
    return 1;
}


/* EN: Update per-device holds and aggregate virtual slots. Suppress orphan
 * ups and duplicate downs; repeats only for known held keyboard keys.
 * RU: Изменить удержание устройства и общий слот. Игнорировать старые up,
 * повторные down; repeat только для удержанной клавиши. */
static int transition(DvmEvdevMapper *mapper, DvmEvdevSource *source, const struct input_event *native,
    StyxRpcInputEvent *event)
{
    unsigned code = dvm_evdev_key(native->code);
    int value = native->value;
    if (!code)
    {
        return 0;
    }
    if (value < 0 || value > 2)
    {
        return -1;
    }
    if (value == 1)
    {
        if (source->held[native->code])
        {
            return 0;
        }
        source->held[native->code] = 1;
        if (mapper->counts[code]++ != 0)
        {
            return 0;
        }
        if (code == 20)
        {
            mapper->flags ^= STYXRPC_INPUT_CAPS;
        }
        else if (code == 144)
        {
            mapper->flags ^= STYXRPC_INPUT_NUM;
        }
    }
    else if (value == 0)
    {
        if (!source->held[native->code])
        {
            return 0;
        }
        source->held[native->code] = 0;
        if (--mapper->counts[code] != 0)
        {
            return 0;
        }
    }
    else if (!source->held[native->code] || code <= STYXRPC_INPUT_SECONDARY)
    {
        return 0;
    }
    if (code <= STYXRPC_INPUT_SECONDARY)
    {
        if (code == STYXRPC_INPUT_SECONDARY && value)
        {
            return 0;
        }
        base(mapper, event, STYXRPC_INPUT_POINTER);
        event->code = code;
        event->phase = value ? 2 : 3;
    }
    else
    {
        base(mapper, event, STYXRPC_INPUT_KEY);
        event->code = code;
        event->phase = value != 0;
        event->flags = mapper->flags;
        event->value = (int32_t)dvm_evdev_ascii(mapper, code);
    }
    return 1;
}


/* EN: Select legacy or high-resolution vertical wheel, carrying fractional
 * remainder across reports. Refuse rather than wrap on unrepresentable delta.
 * RU: Выбрать обычное или точное вертикальное колесо, сохранить дробный
 * остаток между отчётами. Отказать при непредставимом смещении. */
static int wheel(DvmEvdevMapper *mapper, DvmEvdevSource *source,
    const struct input_event *native, StyxRpcInputEvent *event)
{
    int64_t delta = (int64_t)native->value * 256;
#ifdef REL_WHEEL_HI_RES
    if (native->code == REL_WHEEL_HI_RES)
    {
        if (!source->highres)
        {
            return 0;
        }
        delta += source->wheel_fraction;
        source->wheel_fraction = (int)(delta % 120);
        delta /= 120;
    }
    else
#endif
    if (native->code != REL_WHEEL || source->highres)
    {
        return 0;
    }
    if (!delta)
    {
        return 0;
    }
    if (delta < INT32_MIN || delta > INT32_MAX)
    {
        return -1;
    }
    base(mapper, event, STYXRPC_INPUT_WHEEL);
    event->value = (int32_t)delta;
    return 1;
}


/* EN/RU: Contract in input_evdev_internal.h. / Контракт в input_evdev_internal.h. */
int dvm_evdev_translate(DvmEvdevMapper *mapper, unsigned device, const struct input_event *native,
    StyxRpcInputEvent out[DVM_EVDEV_BATCH])
{
    if (device >= mapper->count || (native->type == EV_SYN && native->code == SYN_DROPPED))
    {
        return -1;
    }
    DvmEvdevSource *source = &mapper->sources[device];
    if (native->type == EV_REL && (native->code == REL_X || native->code == REL_Y))
    {
        return accumulate(native->code == REL_X ? &source->dx : &source->dy, native->value) ? 0 : -1;
    }
    if (native->type == EV_SYN && native->code == SYN_REPORT)
    {
        return motion(mapper, source, out);
    }
    if (native->type != EV_KEY && native->type != EV_REL)
    {
        return 0;
    }
    int first = motion(mapper, source, out);
    int second = native->type == EV_KEY ? transition(mapper, source, native, out + first) :
        wheel(mapper, source, native, out + first);
    return second < 0 ? -1 : first + second;
}
