/* Copyright (c) 2026 bhgv
 * [GC:] EN: End-to-end SDL virtual controller → original ABC → listener/cache.
 * RU: Сквозной виртуальный SDL-контроллер → авторский ABC → обработчик/кэш.
 */

#if SDL_VERSION_ATLEAST(2, 0, 14)
namespace
{


/* EN: Own the provider and an independent virtual SDL reference. Release
 * both before the borrowed context dies, including failed test paths.
 * RU: Владеть провайдером и независимой виртуальной ссылкой SDL.
 * Освободить их до удаления заимствованного контекста даже при ошибке. */
class SdlGuestInput
{
public:
    FVM_SdlGameInput *provider; /* Owned provider / Провайдер во владении. */
    SDL_Joystick *joystick;     /* Test's independent reference / Ссылка теста. */
    SDL_JoystickID instance;    /* Current virtual identity / ID виртуального подключения. */


    /* EN: No SDL ownership until open; identity invalid.
     * RU: До open нет владения SDL; ID недействителен. */
    SdlGuestInput() : provider(0), joystick(0), instance(-1)
    {
    }


    /* EN: Locate and detach only the test's virtual connection. SDL device
     * indices can move after a hotplug. RU: Найти и снять лишь виртуальное
     * подключение теста; индексы SDL могут сдвигаться. */
    bool detach()
    {
        if (instance < 0)
        {
            return true;
        }
        const int count = SDL_NumJoysticks();
        for (int i = 0; i < count; ++i)
        {
            if (SDL_JoystickGetDeviceInstanceID(i) == instance)
            {
                if (SDL_JoystickDetachVirtual(i) != 0)
                {
                    return false;
                }
                break;
            }
        }
        instance = -1;
        if (joystick)
        {
            SDL_JoystickClose(joystick);
            joystick = 0;
        }
        return true;
    }


    /* EN: Add one SDL device, open an independent injection reference.
     * RU: Добавить одно устройство SDL, открыть независимую ссылку подачи. */
    bool connect()
    {
        const int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 1, 1, 0);
        if (index < 0)
        {
            return false;
        }
        instance = SDL_JoystickGetDeviceInstanceID(index);
        joystick = SDL_JoystickOpen(index);
        return instance >= 0 && joystick;
    }


    /* EN: Detach virtual device, then release the production adapter.
     * RU: Снять виртуальное устройство, затем освободить адаптер. */
    ~SdlGuestInput()
    {
        if (!detach() && joystick)
        {
            SDL_JoystickClose(joystick);
        }
        fvm_sdl_game_input_close(provider);
    }

private:
    SdlGuestInput(const SdlGuestInput &);
    SdlGuestInput &operator=(const SdlGuestInput &);
};


/* [GC:] EN: Find a virtual connection through real guest getDeviceAt and id,
 * not private registry access. RU: Найти подключение через реальные гостевые
 * getDeviceAt и id, без доступа к внутреннему реестру. */
bool sdl_guest_device(FVM_Object *clip, const FVM_Value &klass, SDL_JoystickID instance,
    FVM_Value &device)
{
    char id[FVM_GAME_INPUT_ID_BYTES];
    std::sprintf(id, "SDL_JOYSTICK_%ld", (long)instance);
    FVM_Value count;
    CHECK(call(clip, NumDevices, 1, &klass, count) == FVM_OK && count.type == FVM_VALUE_NUMBER);
    for (int i = 0; i < count.number; ++i)
    {
        FVM_Value name;
        CHECK(at(clip, DeviceAt, klass, i, device) == FVM_OK && call(clip, ReadId, 1, &device, name) == FVM_OK);
        if (load_name(name, id))
        {
            return true;
        }
    }
    return false;
}


/* [GC:] EN: Consume real SDL offers via guest cache and events. Frame
 * coalescing and positive interval acceptance are verified separately.
 * RU: Получить реальные предложения SDL через кэш и события гостя.
 * Кадровое объединение и положительный интервал проверяются раздельно. */
bool sdl_guest_samples(FVM_Object *clip, FVM_AVM2Movie &plan, SdlGuestInput &input,
    const FVM_Value &device, const FVM_Value &callback)
{
    FVM_Context *context = clip->owner;
    FVM_Value axis, ids, data, out;
    CHECK(at(clip, ControlAt, device, 0, axis) == FVM_OK);
    FVM_ObjectRootScope axis_root(context, axis.object);
    CHECK(text_is(clip, ReadId, axis, "AXIS_0") && flag(clip, Enabled, device, false) &&
        fault(context, call(clip, Value, 1, &axis, out), NativeIOError) &&
        enable(clip, device, true) == FVM_OK && numeric(clip, Value, axis, 0));
    CHECK(change_listener(clip, ListenEvent, axis, callback));
    CHECK(new_vector(context, VectorStringType, 2, false, ids) == FVM_OK);
    FVM_ObjectRootScope ids_root(context, ids.object);
    VectorValue *selected = vector_value(context, ids);
    CHECK(selected && fvm_value_string(&selected->elements[0], "AXIS_0") == FVM_OK &&
        fvm_value_string(&selected->elements[1], "BUTTON_0") == FVM_OK);
    CHECK(new_byte_array(context, 0, data) == FVM_OK);
    FVM_ObjectRootScope data_root(context, data.object);
    ByteArray *bytes = byte_array(context, data);
    CHECK(bytes && start_cache(clip, device, 3, ids) == FVM_OK);
    CHECK(SDL_JoystickSetVirtualAxis(input.joystick, 0, -32768) == 0 &&
        SDL_JoystickSetVirtualButton(input.joystick, 0, 1) == 0 &&
        fvm_sdl_game_input_poll(input.provider, 10.0) == FVM_OK);
    CHECK(fvm_advance(context, 0) == FVM_OK && numeric(clip, Value, axis, 0) &&
        read_cache(clip, device, data, false, 0));
    CHECK(fvm_movieclip_advance(context, clip, 1) == FVM_OK &&
        change_result(clip, plan, 2, axis, -1) &&
        read_cache(clip, device, data, false, 1) && bytes->data.size() == 16 &&
        cache_value(*bytes, 0) == -1 && cache_value(*bytes, 8) == 1);

    CHECK(interval(clip, device, 5) == FVM_OK &&
        SDL_JoystickSetVirtualAxis(input.joystick, 0, 32767) == 0 &&
        fvm_sdl_game_input_poll(input.provider, 11.0) == FVM_OK &&
        numeric(clip, Value, axis, 1) && fvm_sdl_game_input_wait_ms(input.provider) == 5);
    CHECK(SDL_JoystickSetVirtualAxis(input.joystick, 0, 0) == 0 &&
        fvm_sdl_game_input_poll(input.provider, 13.0) == FVM_OK && numeric(clip, Value, axis, 1));
    CHECK(fvm_sdl_game_input_poll(input.provider, 16.0) == FVM_OK &&
        numeric(clip, Value, axis, 0) && fvm_movieclip_advance(context, clip, 1) == FVM_OK &&
        change_result(clip, plan, 3, axis, 0));
    CHECK(read_cache(clip, device, data, false, 2) && bytes->data.size() == 32 &&
        cache_value(*bytes, 0) == 1 && cache_value(*bytes, 8) == 1 &&
        cache_value(*bytes, 16) == 0 && cache_value(*bytes, 24) != cache_value(*bytes, 24));
    CHECK(change_listener(clip, UnlistenEvent, axis, callback));
    return true;
}


/* [GC:] EN: Start the SDL provider before root import, attach/disconnect/
 * reconnect a virtual joystick, observe real typed guest lifecycle events
 * and keep the old device identity rooted across GC.
 * RU: Запустить SDL до импорта корня, подключить/снять/подключить виртуальный
 * джойстик, наблюдать типизированные события и удержать старый объект в GC. */
bool sdl_guest_run(FVM_Context *context, unsigned char version)
{
    const avm2_test::Bytes swf = film(version);
    FVM_Object *clip = 0;
    SdlGuestInput input;
    CHECK(fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_AUTO) == FVM_OK &&
        fvm_load_memory(context, &swf[0], swf.size()) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_sdl_game_input_open(context, &input.provider) == FVM_OK &&
        fvm_swf_root(context, &clip) == FVM_OK && fvm_movieclip_advance(context, clip, 1) == FVM_OK);
    FVM_AVM2Movie *plan = fvm_avm2_domain_plan(fvm_avm2_bound_domain(clip->resource_result.object));
    CHECK(plan && plan->entries.size() == 1);
    FVM_Value klass, source, device, out;
    FVM_Value callback = plan->entries[0].state.values[RecordEvent];
    FVM_ObjectRootScope callback_root(context, callback.object);
    CHECK(resolve(clip, "flash.ui::GameInput", klass) == FVM_OK);
    FVM_ObjectRootScope class_root(context, klass.object);
    CHECK(flag(clip, Supported, klass, true) && call(clip, Construct, 1, &klass, source) == FVM_OK);
    FVM_ObjectRootScope source_root(context, source.object);
    plan->entries[0].state.values[EventCount] = number(0);
    fvm_value_undefined(&plan->entries[0].state.values[LastEvent]);
    CHECK(lifecycle_listener(clip, ListenEvent, source, callback) && fvm_advance(context, 0) == FVM_OK);
    /* Ignore initial attached physical devices, if any; the guest has seen them. */
    plan->entries[0].state.values[EventCount] = number(0);
    CHECK(input.connect() && fvm_sdl_game_input_poll(input.provider, 1.0) == FVM_OK &&
        sdl_guest_device(clip, klass, input.instance, device));
    FVM_ObjectRootScope device_root(context, device.object);
    CHECK(fvm_advance(context, 0) == FVM_OK &&
        lifecycle_result(clip, *plan, 1, "deviceAdded", source.object, device.object));
    CHECK(sdl_guest_samples(clip, *plan, input, device, callback));
    CHECK(input.detach() && fvm_sdl_game_input_poll(input.provider, 17.0) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK && fvm_advance(context, 0) == FVM_OK &&
        lifecycle_result(clip, *plan, 4, "deviceRemoved", source.object, device.object) &&
        flag(clip, Enabled, device, false));
    CHECK(input.connect() && fvm_sdl_game_input_poll(input.provider, 18.0) == FVM_OK &&
        sdl_guest_device(clip, klass, input.instance, out) && out.object != device.object &&
        fvm_advance(context, 0) == FVM_OK &&
        lifecycle_result(clip, *plan, 5, "deviceAdded", source.object, out.object));
    CHECK(lifecycle_listener(clip, UnlistenEvent, source, callback));
    return true;
}


}
#endif


/* EN: Run the real SDL guest path in SWF21/24 with both VM modes and traced
 * strings. A deliberately older SDK or uninitializable SDL skips the test.
 * RU: Выполнить путь SDL-гость в SWF21/24 обоими движками с GC строк.
 * Старый SDK либо недоступный SDL пропускают тест. */
int run_sdl_suite(FVM_Runtime *runtime)
{
#if SDL_VERSION_ATLEAST(2, 0, 14)
    SDL_SetMainReady();
    if (SDL_InitSubSystem(SDL_INIT_JOYSTICK) != 0)
    {
        return 77;
    }
    bool ok = true;
    const unsigned char versions[] = {21, 24};
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    if (runtime)
    {
        for (size_t v = 0; v < sizeof(versions) / sizeof(*versions); ++v)
        {
            for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m)
            {
                FVM_Context *context = 0;
                FVM_ExecutionStats stats;
                stats.struct_size = sizeof(stats);
                bool pass = fvm_context_create(runtime, &context) == FVM_OK &&
                    fvm_execution_set_mode(context, modes[m], 0) == FVM_OK &&
                    fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
                    sdl_guest_run(context, versions[v]) &&
                    fvm_execution_get_stats(context, &stats) == FVM_OK &&
                    (modes[m] == FVM_EXECUTION_JIT && fvm_jit_available() ?
                        stats.native_entries && !stats.fallbacks : stats.interpreter_entries && !stats.native_entries);
                std::printf("SDL GameInput SWF%u mode=%d %s\n", versions[v], modes[m], pass ? "PASS" : "FAIL");
                fvm_context_destroy(context);
                ok = ok && pass;
            }
        }
    }
    SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
    return ok ? 0 : 1;
#else
    (void)runtime;
    std::puts("SKIP SDL SDK lacks virtual joystick support");
    return 77;
#endif
}
