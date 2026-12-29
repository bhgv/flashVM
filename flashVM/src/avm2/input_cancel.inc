/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retire a provisional primary pointer when a host gesture supersedes it.
 * RU: Отменить пробное нажатие, когда хост распознал другой жест.
 */


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result cancel_primary_pointer(FVM_Context *context, FVM_ExecutionWorkScope &work)
{
    FVM_Object *stage = 0;
    FVM_Result result = find_input_stage(context, stage);
    if (result != FVM_OK || !stage)
    {
        return result;
    }
    FVM_ObjectRootScope stage_root(context, stage);
    FVM_Object *press = 0;
    FVM_Object *hover = 0;
    private_object(stage, PressKey.c_str(), press);
    private_object(stage, HoverKey.c_str(), hover);
    FVM_ObjectRootScope press_root(context, press);
    stage->properties.erase(PressKey);
    stage->properties.erase(ButtonKey);
    stage->properties.erase(TextPressKey);
    discard_pointer_click(*stage, false);
    FVM_StageUpdateEventScope redraw(context, true);
    if (fvm_movieclip_is_as3_button(press) && attached_to_stage(press))
    {
        result = fvm_movieclip_button_frame(context, press, hover == press ? FVM_BUTTON_OVER_FRAME : FVM_BUTTON_UP_FRAME, 0);
    }
    return result == FVM_OK ? dispatch_native_event(*stage, PointerCancel, work) : result;
}


/* [GC:] EN/RU: See input_events.hpp. / См. input_events.hpp. */
FVM_Result window_stage_close(FVM_Context *context, FVM_ExecutionWorkScope &work)
{
    FVM_Object *stage = 0;
    const FVM_Result result = find_input_stage(context, stage);
    if (result != FVM_OK || !stage)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, stage);
    return dispatch_native_event(*stage, SocketClose, work); /* Standard Event.CLOSE spelling. */
}
