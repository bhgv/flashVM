/* Copyright (c) 2026 bhgv
 * EN: Real SDL virtual joystick exercise of the optional owner provider.
 * RU: Проверка провайдера владельца на виртуальных джойстиках настоящего SDL.
 */
#define SDL_MAIN_HANDLED
#include "../../src/multimedia/input/sdl_game_input.h"
#include "../../src/core/game_input_registry.hpp"
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "SDL GameInput:%d: %s: %s\n", __LINE__, #test, SDL_GetError()); return false; } } while (0)

#if SDL_VERSION_ATLEAST(2, 0, 14)
namespace
{


/* EN: Identify a registered SDL instance, independent of other host devices.
 * RU: Найти зарегистрированный экземпляр SDL независимо от других устройств. */
bool lookup(FVM_Context *context, SDL_JoystickID instance, FVM_GameInputDeviceInfo &out)
{
    char id[FVM_GAME_INPUT_ID_BYTES];
    std::sprintf(id, "SDL_JOYSTICK_%ld", (long)instance);
    out.struct_size = sizeof(out);
    for (unsigned int i = 0; i < FVM_GAME_INPUT_MAX_DEVICES; ++i)
    {
        if (fvm_game_input_device_at(context, i, &out) != FVM_OK)
        {
            break;
        }
        if (!std::strcmp(out.id, id))
        {
            return true;
        }
    }
    return false;
}


/* EN: Find a virtual joystick's current index by stable SDL instance ID.
 * RU: Найти текущий индекс виртуального джойстика по стабильному ID SDL. */
int index_of(SDL_JoystickID instance)
{
    int count = SDL_NumJoysticks();
    for (int i = 0; i < count; ++i)
    {
        if (SDL_JoystickGetDeviceInstanceID(i) == instance)
        {
            return i;
        }
    }
    return -1;
}


/* EN: Check complete copied control metadata and sample.
 * RU: Проверить полное описание контрола и его значение. */
bool value_is(FVM_Context *context, FVM_GameInputHandle handle, unsigned int index,
    const char *id, double minimum, double value)
{
    FVM_GameInputControlInfo info;
    info.struct_size = sizeof(info);
    CHECK(fvm_game_input_control_at(context, handle, index, &info) == FVM_OK);
    CHECK(!std::strcmp(info.id, id) && info.minimum == minimum && info.maximum == 1.0 && info.value == value);
    return true;
}


/* EN: A separate SDL thread must be able to acquire the joystick lock
 * after the owner has returned from a failed publication.
 * RU: Отдельный поток SDL обязан получить блокировку джойстиков после
 * возврата владельца из неуспешной публикации. */
int SDLCALL take_sdl_lock(void *unused)
{
    (void)unused;
    SDL_LockJoysticks();
    SDL_UnlockJoysticks();
    return 0;
}


/* EN: Join the lock probe; the CTest timeout detects a retained owner lock.
 * RU: Дождаться пробного потока; тайм-аут CTest обнаружит удержание блокировки. */
bool lock_released()
{
    SDL_Thread *thread = SDL_CreateThread(take_sdl_lock, "GameInput lock test", 0);
    CHECK(thread);
    int status = -1;
    SDL_WaitThread(thread, &status);
    CHECK(status == 0);
    return true;
}


/* EN: Exercise initial discovery, normalization, frame and positive interval
 * sampling, hotplug, retirement and subsystem ownership. The caller cleans
 * up the context, provider and virtual handles even on failure.
 * RU: Проверить обнаружение, нормировку, кадровые и интервальные выборки,
 * hotplug, удаление и владение подсистемой. Вызывающий чистит ресурсы
 * при любом результате. */
bool exercise(FVM_Context *context, FVM_SdlGameInput *&provider, SDL_Joystick *&first,
    SDL_JoystickID &first_id, SDL_JoystickID &second_id, SDL_JoystickID &oversize_id)
{
    int available;
    unsigned int count;
    FVM_GameInputDeviceInfo info, second;
    FVM_GameInputHandle frame[FVM_GAME_INPUT_MAX_DEVICES];
    SDL_Event event;
    int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 2, 2, 1);
    CHECK(index >= 0);
    first_id = SDL_JoystickGetDeviceInstanceID(index);
    first = SDL_JoystickOpen(index);
    CHECK(first && first_id >= 0);
    CHECK(fvm_sdl_game_input_open(context, &provider) == FVM_OK && provider);
    FVM_SdlGameInput *unchanged = provider;
    CHECK(fvm_sdl_game_input_open(context, &unchanged) == FVM_INVALID_ARGUMENT && unchanged == provider);
    CHECK(fvm_game_input_status(context, &available, &count) == FVM_OK && available && count >= 1);
    CHECK(lookup(context, first_id, info) && info.control_count == 6);
    const FVM_GameInputHandle token = info.handle;
    CHECK(value_is(context, token, 0, "AXIS_0", -1, 0));
    CHECK(value_is(context, token, 2, "BUTTON_0", 0, 0));
    CHECK(value_is(context, token, 4, "HAT_0_X", -1, 0));

    CHECK(SDL_JoystickSetVirtualAxis(first, 0, -32768) == 0);
    CHECK(SDL_JoystickSetVirtualAxis(first, 1, 32767) == 0);
    CHECK(SDL_JoystickSetVirtualButton(first, 0, 1) == 0);
    CHECK(SDL_JoystickSetVirtualHat(first, 0, SDL_HAT_RIGHTUP) == 0);
    CHECK(fvm_sdl_game_input_poll(provider, 10.0) == FVM_OK);
    CHECK(value_is(context, token, 0, "AXIS_0", -1, 0)); /* Disabled ignores offers. */
    fvm_game_input_set_enabled(context, token, true);
    CHECK(fvm_sdl_game_input_poll(provider, 11.0) == FVM_OK);
    CHECK(value_is(context, token, 0, "AXIS_0", -1, 0)); /* Zero waits for a real frame. */
    CHECK(fvm_game_input_frame_changes(context, frame) == 1 && frame[0] == token);
    CHECK(value_is(context, token, 0, "AXIS_0", -1, -1));
    CHECK(value_is(context, token, 1, "AXIS_1", -1, 1));
    CHECK(value_is(context, token, 2, "BUTTON_0", 0, 1));
    CHECK(value_is(context, token, 3, "BUTTON_1", 0, 0));
    CHECK(value_is(context, token, 4, "HAT_0_X", -1, 1));
    CHECK(value_is(context, token, 5, "HAT_0_Y", -1, -1));
    CHECK(fvm_game_input_take_change(context, token, 0));

    CHECK(fvm_game_input_set_interval(context, token, 3) == FVM_OK);
    CHECK(fvm_sdl_game_input_poll(provider, 12.0) == FVM_OK);
    CHECK(fvm_sdl_game_input_wait_ms(provider) == 3);
    CHECK(SDL_JoystickSetVirtualAxis(first, 0, 0) == 0);
    CHECK(SDL_JoystickSetVirtualButton(first, 0, 0) == 0);
    CHECK(SDL_JoystickSetVirtualHat(first, 0, SDL_HAT_LEFTDOWN) == 0);
    CHECK(fvm_sdl_game_input_poll(provider, 14.0) == FVM_OK);
    CHECK(value_is(context, token, 0, "AXIS_0", -1, -1));
    CHECK(fvm_sdl_game_input_poll(provider, 15.0) == FVM_OK);
    CHECK(value_is(context, token, 0, "AXIS_0", -1, 0));
    CHECK(value_is(context, token, 2, "BUTTON_0", 0, 0));
    CHECK(value_is(context, token, 4, "HAT_0_X", -1, -1));
    CHECK(value_is(context, token, 5, "HAT_0_Y", -1, 1));
    CHECK(fvm_sdl_game_input_poll(provider, 14.0) == FVM_INVALID_ARGUMENT && lock_released());
    CHECK(value_is(context, token, 0, "AXIS_0", -1, 0));

    index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, FVM_GAME_INPUT_MAX_CONTROLS - 2U, 0, 1);
    CHECK(index >= 0);
    second_id = SDL_JoystickGetDeviceInstanceID(index);
    index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, FVM_GAME_INPUT_MAX_CONTROLS, 1, 0);
    CHECK(index >= 0);
    oversize_id = SDL_JoystickGetDeviceInstanceID(index);
    CHECK(fvm_sdl_game_input_poll(provider, 16.0) == FVM_OK);
    CHECK(lookup(context, second_id, second) && second.handle != token &&
        second.control_count == FVM_GAME_INPUT_MAX_CONTROLS);
    CHECK(value_is(context, second.handle, FVM_GAME_INPUT_MAX_CONTROLS - 1U, "HAT_0_Y", -1, 0));
    CHECK(!lookup(context, oversize_id, info));
    CHECK(SDL_JoystickDetachVirtual(index_of(first_id)) == 0);
    CHECK(fvm_sdl_game_input_poll(provider, 17.0) == FVM_OK);
    CHECK(fvm_game_input_device_info(context, token, &info) == FVM_NOT_FOUND);
    CHECK(lookup(context, second_id, info) && info.handle == second.handle);
    /* A user event from a different host subsystem must remain queued. */
    std::memset(&event, 0, sizeof(event));
    event.type = SDL_USEREVENT;
    event.user.code = 719;
    CHECK(SDL_PushEvent(&event) == 1);
    CHECK(fvm_sdl_game_input_poll(provider, 18.0) == FVM_OK);
    CHECK(SDL_PeepEvents(&event, 1, SDL_GETEVENT, SDL_USEREVENT, SDL_USEREVENT) == 1 && event.user.code == 719);
    fvm_sdl_game_input_close(provider);
    provider = 0;
    CHECK(fvm_game_input_status(context, &available, &count) == FVM_OK && !available && !count);
    CHECK(SDL_WasInit(SDL_INIT_JOYSTICK) == SDL_INIT_JOYSTICK);
    CHECK(fvm_sdl_game_input_open(context, &provider) == FVM_OK);
    CHECK(lookup(context, second_id, info) && info.handle > second.handle);
    return true;
}


}
#endif


/* EN: Establish a separate SDL host reference, run and release every resource.
 * An older explicitly selected SDK skips virtual testing; the production
 * provider itself requires only the existing SDL2 2.0.9 baseline.
 * RU: Взять отдельную ссылку SDL хоста, выполнить проверку и очистку.
 * На более старом SDK виртуальный тест пропускается, сам провайдер
 * использует существующий базовый SDL2 2.0.9. */
int main()
{
#if SDL_VERSION_ATLEAST(2, 0, 14)
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *context = 0;
    FVM_SdlGameInput *provider = 0;
    SDL_Joystick *first = 0;
    SDL_JoystickID first_id = -1, second_id = -1, oversize_id = -1;
    SDL_SetMainReady();
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_EVENTS) != 0)
    {
        std::fprintf(stderr, "SDL joystick initialization: %s\n", SDL_GetError());
        return 77;
    }
    bool ok = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &context) == FVM_OK &&
        exercise(context, provider, first, first_id, second_id, oversize_id);
    fvm_sdl_game_input_close(provider);
    const SDL_JoystickID ids[] = {first_id, second_id, oversize_id};
    for (unsigned int i = 0; i < sizeof(ids) / sizeof(*ids); ++i)
    {
        if (ids[i] >= 0 && index_of(ids[i]) >= 0)
        {
            SDL_JoystickDetachVirtual(index_of(ids[i]));
        }
    }
    if (first)
    {
        SDL_JoystickClose(first);
    }
    fvm_context_destroy(context);
    fvm_runtime_destroy(runtime);
    SDL_QuitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_EVENTS);
    if (ok)
    {
        std::puts("PASS SDL virtual joysticks, normalized controls, scheduling, hotplug, ownership");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
#else
    std::puts("SKIP SDL SDK lacks virtual joystick support");
    return 77;
#endif
}
