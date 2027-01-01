/* Copyright (c) 2026 bhgv
 * EN: Copy AVM1 terminal strings over one hosted UniBus endpoint.
 * RU: Передача копий строк терминала AVM1 через один узел UniBus.
 */
#include "player_terminal.h"
#include "../avm2/stage_pointer_input.h"
#include "../capi/channel_options.h"
#include "flashvm/gc_roots.h"
#include <string.h>


/* EN: Claim the single UI port and advertise one receive slot.
 * RU: Занять единственный UI-порт и объявить одно место приёма. */
static void opened(StyxRpcMessagePort *port, void *context)
{
    StyxRpcTerminal *terminal = context;
    if (!terminal->port)
    {
        terminal->port = port;
        styxrpc_terminal_allow(terminal);
    }
}


/* EN: Forget only the exact port that owns this terminal.
 * RU: Очистить терминал только при закрытии его собственного порта. */
static void closed(StyxRpcMessagePort *port, void *context)
{
    StyxRpcTerminal *terminal = context;
    if (terminal->port == port)
    {
        memset(terminal, 0, sizeof(*terminal));
    }
}


/* EN/RU: See player_terminal.h. / См. player_terminal.h. */
int fvm_styxrpc_player_publish_terminal(StyxRpcServer *server, StyxRpcTerminal *terminal)
{
    StyxRpcMessageType types[2];
    StyxRpcMessageSpec spec;
    styxrpc_terminal_types(terminal, types);
    spec.types = types;
    spec.count = 2;
    spec.opened = opened;
    spec.closed = closed;
    spec.context = terminal;
    return styxrpc_messages_publish(server, NULL, &spec) == STYXRPC_OK;
}


/* EN: Accept one counted script frame if the peer's slot has credit.
 * RU: Принять одну строку кадра AS при наличии места на другой стороне. */
static FVM_Result send_frame(FVM_Context *context, FVM_Object *object, unsigned argc,
    const FVM_Value *args, FVM_Value *result, void *state)
{
    StyxRpcTerminal *terminal = state;
    (void)context;
    (void)object;
    if (fvm_channel_as_mode(argc, args, 1) < 0 || args->type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_boolean(result, styxrpc_terminal_send(terminal, args->string, fvm_value_string_size(args)) == STYXRPC_OK);
    return FVM_OK;
}


/* EN: Materialize one counted frame into context-owned string storage.
 * RU: Скопировать один кадр с длиной в хранилище строки контекста. */
static FVM_Result recv_frame(FVM_Context *context, FVM_Object *object, unsigned argc,
    const FVM_Value *args, FVM_Value *result, void *state)
{
    StyxRpcTerminal *terminal = state;
    FVM_Result status;
    FVM_Value bytes;
    unsigned short units[STYXRPC_TERMINAL_MAX];
    size_t count;
    (void)object;
    if (fvm_channel_as_mode(argc, args, 0) < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(result);
    if (!terminal->size)
    {
        return FVM_OK;
    }
    status = fvm_value_string_bytes(&bytes, (const char *)terminal->bytes, terminal->size);
    if (status == FVM_OK)
    {
        status = fvm_value_get_utf16(&bytes, units, sizeof(units) / sizeof(units[0]), &count);
    }
    if (status == FVM_OK)
    {
        status = fvm_value_string_utf16(context, units, count, result);
    }
    if (status == FVM_OK)
    {
        terminal->size = 0;
        styxrpc_terminal_allow(terminal);
    }
    return status;
}


/* EN: Enable owner events for the terminal, optionally rooting an AVM2 callback
 * and requesting traced strings for the next owner safe point.
 * RU: Включить события терминала, при необходимости закрепить обработчик AVM2
 * и запросить сбор строк в ближайшей безопасной точке владельца. */
static FVM_Result enable_notifications(FVM_Context *context, FVM_Object *object, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_Result result;
    (void)state;
    if (argc > 2 || (argc && !fvm_styxrpc_player_avm2_callback(context, args)) ||
        (argc == 2 && args[1].type != FVM_VALUE_BOOLEAN))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (argc)
    {
        result = fvm_object_set(context, object, "onTerminalEvent", args);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (argc == 2)
    {
        result = fvm_object_set(context, object, "traceStrings", &args[1]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_value_boolean(out, 1);
    return fvm_object_set(context, object, "notifications", out);
}


/* EN: Opt the paired view in to acknowledging native window close requests.
 * RU: Передать подтверждение закрытия нативного окна парному представлению. */
static FVM_Result enable_window_close(FVM_Context *context, FVM_Object *object, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    (void)args;
    (void)state;
    if (argc != 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_boolean(out, 1);
    return fvm_object_set(context, object, "windowCloseInStage", out);
}


/* EN: The authored view handles mouse events on its AS3 Stage.
 * RU: Авторское представление обрабатывает события мыши на Stage AS3. */
static FVM_Result enable_stage_pointer(FVM_Context *context, FVM_Object *object, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_Result result;
    (void)object;
    (void)args;
    (void)state;
    if (argc != 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = fvm_enable_stage_pointer_input(context);
    if (result == FVM_OK)
    {
        fvm_value_boolean(out, 1);
    }
    return result;
}


/* EN/RU: See player_terminal.h. / См. player_terminal.h. */
int fvm_styxrpc_player_terminal_enabled(FVM_Context *context)
{
    FVM_Value object, enabled;
    return fvm_get_global(context, "styxTerminal", &object) == FVM_OK && object.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, object.object, "notifications", &enabled) == FVM_OK &&
        enabled.type == FVM_VALUE_BOOLEAN && enabled.boolean;
}


/* EN/RU: See player_terminal.h. / См. player_terminal.h. */
FVM_Result fvm_styxrpc_player_terminal_event(FVM_Context *context, FVM_Object *root, FVM_Value *out, int *avm2)
{
    FVM_Value terminal, callback;
    *avm2 = 0;
    if (fvm_get_global(context, "styxTerminal", &terminal) == FVM_OK && terminal.type == FVM_VALUE_OBJECT &&
        fvm_object_get(context, terminal.object, "onTerminalEvent", &callback) == FVM_OK &&
        callback.type == FVM_VALUE_OBJECT)
    {
        *avm2 = 1;
        return fvm_styxrpc_player_avm2_turn(context, &callback, out);
    }
    return fvm_object_call(context, root, "onTerminalEvent", 0, NULL, out);
}


/* EN/RU: See player_terminal.h. / См. player_terminal.h. */
FVM_Result fvm_styxrpc_player_terminal(FVM_Context *context, StyxRpcTerminal *terminal)
{
    FVM_GCRootScope *roots;
    FVM_Value object, bidir;
    FVM_Result status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_undefined(&object);
    status = fvm_object_create(context, &object.object);
    if (status == FVM_OK)
    {
        object.type = FVM_VALUE_OBJECT;
        status = fvm_gc_roots_add(roots, &object);
    }
    if (status == FVM_OK)
    {
        fvm_value_boolean(&bidir, 1);
        status = fvm_object_set(context, object.object, "bidir", &bidir);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "send", send_frame, terminal, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "recv", recv_frame, terminal, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "enableNotifications", enable_notifications,
            NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "enableWindowClose", enable_window_close,
            NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "enableStagePointer", enable_stage_pointer,
            NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "previewGLB",
            fvm_styxrpc_player_preview_glb, NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "previewModelGLB",
            fvm_styxrpc_player_preview_model_glb, NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "previewMotionGLB",
            fvm_styxrpc_player_preview_motion_glb, NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "previewSTL",
            fvm_styxrpc_player_preview_stl, NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object.object, "previewPLY",
            fvm_styxrpc_player_preview_ply, NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_set_global(context, "styxTerminal", &object);
    }
    fvm_gc_roots_end(roots);
    return status;
}
