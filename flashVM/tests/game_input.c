/* Copyright (c) 2026 bhgv
 * EN: Source-built host game input regression, no OS controller required.
 * RU: Проверка нативного игрового ввода из исходников, без OS-контроллера.
 */
#include "flashvm/game_input.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(test) do { if (!(test)) { fprintf(stderr, "game input:%d: %s\n", __LINE__, #test); return 0; } } while (0)


/* EN: Build one independent control descriptor with a copied bounded label.
 * RU: Собрать независимое описание контрола с ограниченной строкой. */
static void control(FVM_GameInputControlInfo *out, const char *id, double low, double high, double value)
{
    memset(out, 0, sizeof(*out));
    out->struct_size = sizeof(*out);
    strcpy(out->id, id);
    out->minimum = low;
    out->maximum = high;
    out->value = value;
}


/* EN: Read copied metadata/sample through the public ABI.
 * RU: Прочитать копии метаданных и значения через публичный ABI. */
static int value_is(FVM_Context *context, FVM_GameInputHandle handle, unsigned int index, const char *id, double value)
{
    FVM_GameInputControlInfo out;
    out.struct_size = sizeof(out);
    CHECK(fvm_game_input_control_at(context, handle, index, &out) == FVM_OK);
    CHECK(!strcmp(out.id, id) && out.value == value);
    return 1;
}


/* EN: Validate a full host lifecycle and failure transactions in two contexts.
 * RU: Проверить полный цикл хоста и транзакционные отказы в двух контекстах. */
static int exercise(FVM_Context *a, FVM_Context *b)
{
    FVM_GameInputControlInfo controls[2], out;
    FVM_GameInputDeviceInfo info;
    FVM_GameInputHandle first = 999, second = 999, fresh = 999, bad = 999;
    int available = 7, enabled = 7;
    unsigned long interval = 7;
    unsigned int count = 7;
    double samples[2];
    char id[] = "pad-a";
    char name[] = "Controller";
    char invalid_name[FVM_GAME_INPUT_NAME_BYTES];
    control(&controls[0], "AXIS_0", -1.0, 1.0, 0.0);
    control(&controls[1], "BUTTON_0", 0.0, 1.0, 0.0);
    memset(&info, 0, sizeof(info));
    info.struct_size = sizeof(info);
    CHECK(fvm_game_input_status(a, &available, &count) == FVM_OK && !available && !count);
    CHECK(fvm_game_input_attach(a, id, name, 2, controls, &first) == FVM_UNSUPPORTED && first == 999);
    CHECK(fvm_game_input_set_available(a, 2) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_game_input_set_available(a, 1) == FVM_OK);
    CHECK(fvm_game_input_status(a, &available, &count) == FVM_OK && available && !count);
    CHECK(fvm_game_input_attach(a, id, name, 2, controls, &first) == FVM_OK && first != 999 && first);
    id[0] = 'X';
    name[0] = 'X';
    controls[0].id[0] = 'X';
    controls[0].value = 1.0;
    CHECK(fvm_game_input_device_at(a, 0, &info) == FVM_OK && info.handle == first &&
        !strcmp(info.id, "pad-a") && !strcmp(info.name, "Controller") && info.control_count == 2);
    CHECK(value_is(a, first, 0, "AXIS_0", 0.0));
    CHECK(fvm_game_input_status(b, &available, &count) == FVM_OK && !available && !count);
    CHECK(fvm_game_input_device_info(b, first, &info) == FVM_NOT_FOUND && info.handle == first);
    CHECK(fvm_game_input_attach(a, "pad-a", "", 0, 0, &bad) == FVM_INVALID_ARGUMENT && bad == 999);
    memset(invalid_name, 'a', sizeof(invalid_name));
    CHECK(fvm_game_input_attach(a, "bad", invalid_name, 0, 0, &bad) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_game_input_attach(a, "\xc0\xaf", "", 0, 0, &bad) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_game_input_attach(a, "bad", "", FVM_GAME_INPUT_MAX_CONTROLS + 1U, controls, &bad) == FVM_INVALID_ARGUMENT);
    control(&controls[0], "same", -1, 1, 0);
    control(&controls[1], "same", 0, 1, 0);
    CHECK(fvm_game_input_attach(a, "bad", "", 2, controls, &bad) == FVM_INVALID_ARGUMENT);
    control(&controls[1], "different", -HUGE_VAL, 1, 0);
    CHECK(fvm_game_input_attach(a, "bad", "", 2, controls, &bad) == FVM_INVALID_ARGUMENT);
    CHECK(bad == 999);
    CHECK(fvm_game_input_attach(a, "pad-b", "Two", 0, 0, &second) == FVM_OK && second != first);
    CHECK(fvm_game_input_publish(a, second, 0, 0) == FVM_OK);
    samples[0] = 0.25;
    samples[1] = 1.0;
    CHECK(fvm_game_input_publish(a, first, 2, samples) == FVM_OK);
    CHECK(value_is(a, first, 0, "AXIS_0", 0.25) && value_is(a, first, 1, "BUTTON_0", 1.0));
    CHECK(fvm_game_input_get_sampling(a, first, &enabled, &interval) == FVM_OK && !enabled && !interval &&
        fvm_game_input_offer(a, first, 0, 2, samples) == FVM_UNSUPPORTED &&
        fvm_game_input_offer(a, first, -1, 2, samples) == FVM_INVALID_ARGUMENT &&
        fvm_game_input_offer(a, first, HUGE_VAL, 2, samples) == FVM_INVALID_ARGUMENT);
    CHECK(
        fvm_game_input_get_sampling(b, first, &enabled, &interval) == FVM_NOT_FOUND && !enabled && !interval &&
        fvm_game_input_get_sampling(a, first, 0, &interval) == FVM_INVALID_ARGUMENT && !interval);
    CHECK(fvm_game_input_get_usable(a, first, &available) == FVM_OK && available == 1 &&
        fvm_game_input_set_usable(a, first, 2) == FVM_INVALID_ARGUMENT &&
        fvm_game_input_set_usable(a, first, 0) == FVM_OK &&
        fvm_game_input_get_usable(a, first, &available) == FVM_OK && available == 0);
    CHECK(fvm_game_input_status(a, &available, &count) == FVM_OK && available && count == 2 &&
        fvm_game_input_get_usable(b, first, &available) == FVM_NOT_FOUND && available == 1 &&
        fvm_game_input_set_usable(b, first, 0) == FVM_NOT_FOUND &&
        fvm_game_input_get_usable(a, first, 0) == FVM_INVALID_ARGUMENT);
    samples[0] = 0.5;
    CHECK(fvm_game_input_publish(a, first, 2, samples) == FVM_UNSUPPORTED &&
        value_is(a, first, 0, "AXIS_0", 0.25) &&
        fvm_game_input_set_usable(a, first, 1) == FVM_OK &&
        fvm_game_input_get_usable(a, first, &available) == FVM_OK && available == 1);
    samples[0] = -1.0;
    samples[1] = HUGE_VAL;
    CHECK(fvm_game_input_publish(a, first, 2, samples) == FVM_INVALID_ARGUMENT);
    CHECK(value_is(a, first, 0, "AXIS_0", 0.25) && value_is(a, first, 1, "BUTTON_0", 1.0));
    CHECK(fvm_game_input_publish(a, first, 1, samples) == FVM_INVALID_ARGUMENT);
    samples[1] = 0.0;
    CHECK(fvm_game_input_publish(a, first, 2, samples) == FVM_OK && value_is(a, first, 0, "AXIS_0", -1.0));
    out.struct_size = 0;
    CHECK(fvm_game_input_control_at(a, first, 0, &out) == FVM_INVALID_ARGUMENT);
    out.struct_size = sizeof(out);
    out.value = 42.0;
    CHECK(fvm_game_input_control_at(a, first, 2, &out) == FVM_NOT_FOUND && out.value == 42.0);
    CHECK(fvm_game_input_detach(a, first) == FVM_OK && fvm_game_input_detach(a, first) == FVM_NOT_FOUND);
    CHECK(fvm_game_input_device_at(a, 0, &info) == FVM_OK && info.handle == second);
    CHECK(fvm_game_input_publish(a, first, 2, samples) == FVM_NOT_FOUND &&
        fvm_game_input_set_usable(a, first, 0) == FVM_NOT_FOUND &&
        fvm_game_input_get_usable(a, first, &available) == FVM_NOT_FOUND && available == 1);
    CHECK(fvm_game_input_attach(a, "pad-a", "Reconnect", 0, 0, &fresh) == FVM_OK && fresh != first && fresh != second);
    CHECK(fvm_game_input_set_available(a, 0) == FVM_OK && fvm_game_input_status(a, &available, &count) == FVM_OK && !available && !count);
    CHECK(fvm_game_input_device_info(a, fresh, &info) == FVM_NOT_FOUND);
    CHECK(fvm_game_input_set_available(a, 1) == FVM_OK &&
        fvm_game_input_attach(a, "pad-a", "", 0, 0, &first) == FVM_OK && first > fresh);
    return 1;
}


/* EN: Exercise maximum device and control counts without allocating on publish.
 * RU: Проверить максимумы устройств и контролов без выделения при publish. */
static int limits(FVM_Context *context)
{
    FVM_GameInputControlInfo controls[FVM_GAME_INPUT_MAX_CONTROLS];
    FVM_GameInputHandle handles[FVM_GAME_INPUT_MAX_DEVICES], rejected = 999;
    FVM_GameInputDeviceInfo info;
    unsigned int i, count;
    int available;
    char id[32];
    CHECK(fvm_game_input_set_available(context, 0) == FVM_OK && fvm_game_input_set_available(context, 1) == FVM_OK);
    for (i = 0; i < FVM_GAME_INPUT_MAX_CONTROLS; ++i)
    {
        sprintf(id, "CONTROL_%u", i);
        control(controls + i, id, 0, 1, 0);
    }
    for (i = 0; i < FVM_GAME_INPUT_MAX_DEVICES; ++i)
    {
        sprintf(id, "PAD_%u", i);
        CHECK(fvm_game_input_attach(context, id, "", FVM_GAME_INPUT_MAX_CONTROLS, controls, handles + i) == FVM_OK);
    }
    CHECK(fvm_game_input_status(context, &available, &count) == FVM_OK && available && count == FVM_GAME_INPUT_MAX_DEVICES);
    CHECK(fvm_game_input_attach(context, "overflow", "", 0, 0, &rejected) == FVM_OUT_OF_MEMORY && rejected == 999);
    CHECK(fvm_game_input_detach(context, handles[0]) == FVM_OK);
    info.struct_size = sizeof(info);
    CHECK(fvm_game_input_device_at(context, 0, &info) == FVM_OK && info.handle == handles[1]);
    CHECK(fvm_game_input_attach(context, "replacement", "", 0, 0, &rejected) == FVM_OK &&
        rejected > handles[FVM_GAME_INPUT_MAX_DEVICES - 1]);
    return 1;
}


/* EN: Run both cases, clean all native state even on a failed check.
 * RU: Выполнить оба случая и освободить нативное состояние при любом результате. */
int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *a = 0, *b = 0;
    int ok = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &a) == FVM_OK &&
        fvm_context_create(runtime, &b) == FVM_OK &&
        exercise(a, b) && limits(a);
    fvm_context_destroy(b);
    fvm_context_destroy(a);
    fvm_runtime_destroy(runtime);
    if (ok)
    {
        puts("PASS native GameInput snapshots, limits, isolation, loss and transaction");
    }
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
