/* Copyright (c) 2026 bhgv
 * EN: Read/change a portable cursor without any window toolkit.
 * RU: Прочитать и изменить переносимый курсор без оконного SDK.
 */
#include "flashvm/mouse.h"
#include <stdio.h>
#include <stdlib.h>


/* EN: Read the owner-local state and verify its three independent fields.
 * RU: Прочитать состояние владельца и проверить три независимых поля. */
static int matches(FVM_Context *context, FVM_CursorKind kind, int visible, int persistent)
{
    FVM_CursorState state;
    state.struct_size = sizeof(state);
    return fvm_input_get_cursor_state(context, &state) == FVM_OK &&
        state.kind == kind && state.visible == visible && state.persistent == persistent;
}


int main(void)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_Context *first = 0;
    FVM_Context *other = 0;
    int previous = 0;
    int ok;

    ok = fvm_config_init(&config) == FVM_OK &&
        fvm_runtime_create(&config, &runtime) == FVM_OK &&
        fvm_context_create(runtime, &first) == FVM_OK &&
        fvm_context_create(runtime, &other) == FVM_OK &&
        matches(first, FVM_CURSOR_AUTO, 1, 0) &&
        matches(other, FVM_CURSOR_AUTO, 1, 0);

    /* EN: A presenter declares a capability and can apply each request itself.
     * RU: Отображающий адаптер объявляет возможность и сам применяет запрос. */
    ok = ok && fvm_input_set_cursor_persistent(first, 1) == FVM_OK &&
        fvm_input_set_cursor_kind(first, FVM_CURSOR_HAND) == FVM_OK &&
        fvm_input_set_cursor_visible(first, 0, &previous) == FVM_OK &&
        previous == 1 && matches(first, FVM_CURSOR_HAND, 0, 1) &&
        matches(other, FVM_CURSOR_AUTO, 1, 0) &&
        fvm_input_set_cursor_kind(first, FVM_CURSOR_IBEAM) == FVM_OK &&
        matches(first, FVM_CURSOR_IBEAM, 0, 1) &&
        fvm_input_set_cursor_visible(first, 1, &previous) == FVM_OK &&
        previous == 0 && matches(first, FVM_CURSOR_IBEAM, 1, 1);

    fvm_context_destroy(other);
    fvm_context_destroy(first);
    fvm_runtime_destroy(runtime);
    if (!ok)
    {
        fputs("Cursor request failed\n", stderr);
        return EXIT_FAILURE;
    }
    puts("PASS independent C90 cursor requests");
    return EXIT_SUCCESS;
}
