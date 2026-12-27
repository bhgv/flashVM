/* FlashVM: allocation-free context-owned cursor request, independent of native window SDKs. */
#include "../core/mouse_state.hpp"
#include "../core/cursor_image.hpp"


/* Return requested visibility, not an OS cursor/global display state. */
extern "C" FVM_Result fvm_input_get_cursor_visible(FVM_Context *context, int *visible)
{
    if (!fvm_mouse_context_usable(context) || !visible)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *visible = context->cursor_visible ? 1 : 0;
    return FVM_OK;
}


/* Publish the logical request atomically on the owner thread and report the old logical state. */
extern "C" FVM_Result fvm_input_set_cursor_visible(FVM_Context *context, int visible, int *previous)
{
    if (!fvm_mouse_context_usable(context) || (visible != 0 && visible != 1) || !previous)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const int before = context->cursor_visible ? 1 : 0;
    context->cursor_visible = visible != 0;
    *previous = before;
    return FVM_OK;
}


/* EN/RU: See flashvm/mouse.h. / См. flashvm/mouse.h. */
extern "C" FVM_Result fvm_input_get_cursor_state(FVM_Context *context, FVM_CursorState *state)
{
    if (!fvm_mouse_context_usable(context) || !state || state->struct_size != sizeof(*state))
    {
        return FVM_INVALID_ARGUMENT;
    }
    state->kind = context->cursor_kind;
    state->visible = context->cursor_visible ? 1 : 0;
    state->persistent = context->cursor_persistent ? 1 : 0;
    return FVM_OK;
}


/* EN/RU: See flashvm/mouse.h. / См. flashvm/mouse.h. */
extern "C" FVM_Result fvm_input_set_cursor_kind(FVM_Context *context, FVM_CursorKind kind)
{
    if (!fvm_mouse_context_usable(context) || kind < FVM_CURSOR_AUTO || kind > FVM_CURSOR_IBEAM)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_cursor_image_clear_selection(context);
    context->cursor_kind = kind;
    return FVM_OK;
}


/* EN/RU: See flashvm/mouse.h. / См. flashvm/mouse.h. */
extern "C" FVM_Result fvm_input_set_cursor_persistent(FVM_Context *context, int persistent)
{
    if (!fvm_mouse_context_usable(context) || (persistent != 0 && persistent != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->cursor_persistent = persistent != 0;
    return FVM_OK;
}
