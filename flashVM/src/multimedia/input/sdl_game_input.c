/* Copyright (c) 2026 bhgv
 * EN: SDL2 raw joystick discovery, bounded descriptors and coherent samples.
 * RU: Обнаружение джойстиков SDL2, ограниченные описания и целостные выборки.
 */
#define SDL_MAIN_HANDLED
#include "sdl_game_input.h"
#include "flashvm/utf8.h"
#include <SDL.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FVM_SDL_AXIS_NEGATIVE_SCALE 32768.0 /* Sint16 negative endpoint / Отрицательный предел. */
#define FVM_SDL_AXIS_POSITIVE_SCALE 32767.0 /* Sint16 positive endpoint / Положительный предел. */
#define FVM_SDL_HAT_COMPONENTS 2U          /* X and Y axes per hat / Оси X, Y каждого hat. */


/* EN: One open SDL instance and its immutable VM control layout.
 * RU: Открытый экземпляр SDL и неизменная схема его контролов VM. */
typedef struct FVM_SdlGameInputDevice
{
    SDL_Joystick *joystick;        /* Owned SDL reference / Ссылка SDL во владении. */
    SDL_JoystickID instance;       /* SDL connection identity / ID подключения SDL. */
    FVM_GameInputHandle handle;    /* Context-local token / Маркер контекста. */
    unsigned int axes;             /* Number of analog axes / Аналоговые оси. */
    unsigned int buttons;          /* Number of digital buttons / Кнопки. */
    unsigned int hats;             /* Number of directional hats / Переключатели направлений. */
} FVM_SdlGameInputDevice;


/* EN: Exclusive native provider, retaining no managed objects.
 * RU: Монопольный нативный провайдер без управляемых объектов. */
struct FVM_SdlGameInput
{
    FVM_Context *context;                              /* Borrowed live context / Живой контекст взаймы. */
    unsigned int wait_ms;                              /* Current poll bound / Предел ожидания опроса. */
    unsigned int count;                                /* Live array length / Длина массива. */
    FVM_SdlGameInputDevice devices[FVM_GAME_INPUT_MAX_DEVICES]; /* Owned connections / Подключения. */
};


/* EN: Normalize the whole signed SDL axis, preserving both exact endpoints
 * and zero. RU: Нормировать знаковую ось SDL с точными краями и нулём. */
static double axis_value(Sint16 value)
{
    return value < 0 ? value / FVM_SDL_AXIS_NEGATIVE_SCALE : value / FVM_SDL_AXIS_POSITIVE_SCALE;
}


/* EN: Calculate the immutable descriptor count; validated during discovery.
 * RU: Вычислить неизменное число контролов, проверенное при обнаружении. */
static unsigned int control_count(const FVM_SdlGameInputDevice *device)
{
    return device->axes + device->buttons + device->hats * FVM_SDL_HAT_COMPONENTS;
}


/* EN: Read raw controls in descriptor order; hats use right/down as +1.
 * Out has room for control_count(device) values; no context is mutated.
 * RU: Прочитать контролы по порядку; вправо/вниз — +1 для hat.
 * out вмещает control_count(device) значений; контекст не меняется. */
static void read_snapshot(const FVM_SdlGameInputDevice *device, double *out)
{
    unsigned int i;
    for (i = 0; i < device->axes; ++i)
    {
        *out++ = axis_value(SDL_JoystickGetAxis(device->joystick, (int)i));
    }
    for (i = 0; i < device->buttons; ++i)
    {
        *out++ = SDL_JoystickGetButton(device->joystick, (int)i) ? 1.0 : 0.0;
    }
    for (i = 0; i < device->hats; ++i)
    {
        Uint8 hat = SDL_JoystickGetHat(device->joystick, (int)i);
        *out++ = (hat & SDL_HAT_RIGHT) ? 1.0 : ((hat & SDL_HAT_LEFT) ? -1.0 : 0.0);
        *out++ = (hat & SDL_HAT_DOWN) ? 1.0 : ((hat & SDL_HAT_UP) ? -1.0 : 0.0);
    }
}


/* EN: Write copied control metadata and the initial sample. Only bounded
 * numeric labels are generated; device counts were validated first.
 * RU: Записать описание и исходную выборку. Метки числовые и ограниченные;
 * размеры проверены заранее. */
static void describe(const FVM_SdlGameInputDevice *device, FVM_GameInputControlInfo *out)
{
    double values[FVM_GAME_INPUT_MAX_CONTROLS];
    unsigned int i, index = 0;
    read_snapshot(device, values);
    for (i = 0; i < control_count(device); ++i)
    {
        out[i].struct_size = sizeof(out[i]);
        out[i].minimum = -1.0;
        out[i].maximum = 1.0;
        out[i].value = values[i];
    }
    for (i = 0; i < device->axes; ++i, ++index)
    {
        sprintf(out[index].id, "AXIS_%u", i);
    }
    for (i = 0; i < device->buttons; ++i, ++index)
    {
        sprintf(out[index].id, "BUTTON_%u", i);
        out[index].minimum = 0.0;
    }
    for (i = 0; i < device->hats; ++i)
    {
        sprintf(out[index++].id, "HAT_%u_X", i);
        sprintf(out[index++].id, "HAT_%u_Y", i);
    }
}


/* EN: Check whether this exact SDL connection is already owned.
 * RU: Проверить владение именно этим подключением SDL. */
static int known(const FVM_SdlGameInput *provider, SDL_JoystickID instance)
{
    unsigned int i;
    for (i = 0; i < provider->count; ++i)
    {
        if (provider->devices[i].instance == instance)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Accept only complete supported layouts. Trackballs are relative and
 * not represented; don't silently truncate excess controls.
 * RU: Принять полный поддерживаемый набор. Trackball относительный,
 * не представлен; избыточные контролы не обрезаются молча. */
static int read_layout(FVM_SdlGameInputDevice *device)
{
    int axes = SDL_JoystickNumAxes(device->joystick);
    int buttons = SDL_JoystickNumButtons(device->joystick);
    int hats = SDL_JoystickNumHats(device->joystick);
    if (axes < 0 || buttons < 0 || hats < 0 ||
        axes > (int)FVM_GAME_INPUT_MAX_CONTROLS || buttons > (int)FVM_GAME_INPUT_MAX_CONTROLS ||
        hats > (int)(FVM_GAME_INPUT_MAX_CONTROLS / FVM_SDL_HAT_COMPONENTS))
    {
        return 0;
    }
    device->axes = (unsigned int)axes;
    device->buttons = (unsigned int)buttons;
    device->hats = (unsigned int)hats;
    return control_count(device) > 0 && control_count(device) <= FVM_GAME_INPUT_MAX_CONTROLS;
}


/* EN: Borrow SDL's display name only if it fits a valid UTF-8 registry label.
 * No pointer persists past the immediate attach call. RU: Заимствовать имя
 * SDL только если оно корректное UTF-8 и умещается; указатель не хранится. */
static const char *device_name(SDL_Joystick *joystick)
{
    const char *name = SDL_JoystickName(joystick);
    size_t size = 0;
    if (name)
    {
        while (size < FVM_GAME_INPUT_NAME_BYTES && name[size])
        {
            ++size;
        }
        if (size && size < FVM_GAME_INPUT_NAME_BYTES && fvm_utf8_validate(name, size, 0) == FVM_UTF8_OK)
        {
            return name;
        }
    }
    return "SDL joystick";
}


/* EN: Try one enumeration index, which can move during discovery. Commit the
 * local handle only after the actual instance and VM registration agree.
 * A disappearing/unopenable/oversized joystick is skipped, not fatal.
 * RU: Попытаться открыть индекс, который может измениться. Записать маркер
 * только после проверки экземпляра и регистрации VM. Исчезнувшее,
 * недоступное или слишком большое устройство пропускается. */
static FVM_Result discover(FVM_SdlGameInput *provider, int index)
{
    FVM_SdlGameInputDevice device;
    FVM_GameInputControlInfo controls[FVM_GAME_INPUT_MAX_CONTROLS];
    char id[FVM_GAME_INPUT_ID_BYTES];
    FVM_Result result;
    memset(&device, 0, sizeof(device));
    device.instance = SDL_JoystickGetDeviceInstanceID(index);
    if (device.instance < 0 || known(provider, device.instance))
    {
        return FVM_OK;
    }
    device.joystick = SDL_JoystickOpen(index);
    if (!device.joystick)
    {
        return FVM_OK;
    }
    if (SDL_JoystickInstanceID(device.joystick) != device.instance ||
        !SDL_JoystickGetAttached(device.joystick) || !read_layout(&device))
    {
        SDL_JoystickClose(device.joystick);
        return FVM_OK;
    }
    describe(&device, controls);
    if (!SDL_JoystickGetAttached(device.joystick))
    {
        SDL_JoystickClose(device.joystick);
        return FVM_OK;
    }
    sprintf(id, "SDL_JOYSTICK_%ld", (long)device.instance);
    result = fvm_game_input_attach(provider->context, id, device_name(device.joystick),
        control_count(&device), controls, &device.handle);
    if (result != FVM_OK)
    {
        SDL_JoystickClose(device.joystick);
        return result;
    }
    provider->devices[provider->count++] = device;
    return FVM_OK;
}


/* EN: Retire disconnected instances before discovering new ones, keeping
 * surviving enumeration order. Always close the owned SDL reference.
 * RU: Снять отключённые экземпляры перед обнаружением новых, сохраняя
 * порядок оставшихся. Всегда закрыть свою ссылку SDL. */
static FVM_Result retire(FVM_SdlGameInput *provider, unsigned int index)
{
    FVM_SdlGameInputDevice *device = provider->devices + index;
    FVM_Result result = fvm_game_input_detach(provider->context, device->handle);
    SDL_JoystickClose(device->joystick);
    --provider->count;
    memmove(device, device + 1, (provider->count - index) * sizeof(*device));
    return result;
}


/* EN: Supply one enabled complete snapshot. A device disappearing while
 * reading is retired instead of publishing spurious zeroes.
 * RU: Предложить полный снимок включённого устройства. Исчезнувшее
 * при чтении устройство снимается вместо публикации ложных нулей. */
static FVM_Result offer(FVM_SdlGameInput *provider, unsigned int index, double milliseconds)
{
    FVM_SdlGameInputDevice *device = provider->devices + index;
    double values[FVM_GAME_INPUT_MAX_CONTROLS];
    unsigned long interval;
    int enabled;
    FVM_Result result = fvm_game_input_get_sampling(provider->context, device->handle, &enabled, &interval);
    if (result != FVM_OK || !enabled)
    {
        return result;
    }
    if (interval && interval < provider->wait_ms)
    {
        provider->wait_ms = (unsigned int)interval;
    }
    read_snapshot(device, values);
    if (!SDL_JoystickGetAttached(device->joystick))
    {
        return retire(provider, index);
    }
    return fvm_game_input_offer(provider->context, device->handle, milliseconds,
        control_count(device), values);
}


/* EN: Reconcile and read under the SDL joystick lock. This prevents a
 * different SDL host thread from changing enumeration or the sampled controls
 * midway through one snapshot. No guest code or SDL event pump here.
 * RU: Сверка и чтение под блокировкой джойстиков SDL. Другой поток SDL
 * не меняет перечисление или значения посреди снимка. Без выполнения гостя
 * и без прокачки событий SDL. */
static FVM_Result poll_locked(FVM_SdlGameInput *provider, double milliseconds)
{
    unsigned int i;
    int index, total;
    FVM_Result result;
    i = 0;
    while (i < provider->count)
    {
        if (!SDL_JoystickGetAttached(provider->devices[i].joystick))
        {
            result = retire(provider, i);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        else
        {
            ++i;
        }
    }
    total = SDL_NumJoysticks();
    for (index = 0; index < total && provider->count < FVM_GAME_INPUT_MAX_DEVICES; ++index)
    {
        result = discover(provider, index);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    i = 0;
    while (i < provider->count)
    {
        unsigned int before = provider->count;
        result = offer(provider, i, milliseconds);
        if (result != FVM_OK)
        {
            return result;
        }
        if (before == provider->count)
        {
            ++i;
        }
    }
    return FVM_OK;
}


/* EN/RU: Contract / договор — sdl_game_input.h. */
FVM_Result fvm_sdl_game_input_poll(FVM_SdlGameInput *provider, double milliseconds)
{
    FVM_Result result;
    if (!provider)
    {
        return FVM_OK;
    }
    if (!(milliseconds >= 0.0 && milliseconds <= DBL_MAX))
    {
        return FVM_INVALID_ARGUMENT;
    }
    provider->wait_ms = FVM_SDL_GAME_INPUT_WAIT_MS;
    /* EN: Refresh before locking: the update may publish SDL events.
     * RU: Обновить до блокировки: update может доставить события SDL. */
    SDL_JoystickUpdate();
    SDL_LockJoysticks();
    result = poll_locked(provider, milliseconds);
    SDL_UnlockJoysticks();
    return result;
}


/* EN/RU: Contract / договор — sdl_game_input.h. */
FVM_Result fvm_sdl_game_input_open(FVM_Context *context, FVM_SdlGameInput **out)
{
    FVM_SdlGameInput *provider;
    unsigned int count;
    int available;
    FVM_Result result;
    if (!out || fvm_game_input_status(context, &available, &count) != FVM_OK || available)
    {
        return FVM_INVALID_ARGUMENT;
    }
    provider = (FVM_SdlGameInput *)calloc(1, sizeof(*provider));
    if (!provider)
    {
        return FVM_OUT_OF_MEMORY;
    }
    provider->context = context;
    SDL_SetMainReady();
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) != 0)
    {
        free(provider);
        return FVM_UNSUPPORTED;
    }
    result = fvm_game_input_set_available(context, 1);
    if (result != FVM_OK)
    {
        SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
        free(provider);
        return result;
    }
    result = fvm_sdl_game_input_poll(provider, 0.0);
    if (result != FVM_OK)
    {
        fvm_sdl_game_input_close(provider);
        return result;
    }
    *out = provider;
    return FVM_OK;
}


/* EN/RU: Contract / договор — sdl_game_input.h. */
unsigned int fvm_sdl_game_input_wait_ms(const FVM_SdlGameInput *provider)
{
    return provider ? provider->wait_ms : FVM_SDL_GAME_INPUT_WAIT_MS;
}


/* EN/RU: Contract / договор — sdl_game_input.h. */
void fvm_sdl_game_input_close(FVM_SdlGameInput *provider)
{
    if (!provider)
    {
        return;
    }
    while (provider->count)
    {
        retire(provider, provider->count - 1U);
    }
    fvm_game_input_set_available(provider->context, 0);
    SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
    free(provider);
}
