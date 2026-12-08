/* Copyright (c) 2026 bhgv
 * EN: Verify exact SWD locations for identical authored input handlers.
 * RU: Проверить точные позиции SWD одинаковых авторских обработчиков ввода.
 */
#include "flashvm/clip_actions.h"


/* EN: Append a bounded tag and return its payload offset in the supplied SWF.
 * RU: Дописать тег и вернуть смещение его содержимого в указанном SWF. */
static size_t event_tag(Bytes &swf, unsigned tag, const Bytes &body)
{
    const unsigned long size = (unsigned long)body.data.size();
    swf.number((tag << 6) | (size < 63 ? size : 63), 2);
    if (size >= 63)
    {
        swf.number(size);
    }
    const size_t start = swf.data.size();
    for (size_t i = 0; i < body.data.size(); ++i)
    {
        swf.byte(body.data[i]);
    }
    return start;
}


/* EN: Write two matching KeyPress records and their exact bytecode positions.
 * RU: Записать два обработчика KeyPress и точные позиции их байткода. */
static void event_actions(Bytes &body, bool button, size_t (&positions)[2])
{
    const unsigned char code[] = {0x96, 2, 0, 5, 1, 0x17, 0x96, 2, 0, 5, 0, 0x17, 0};
    for (unsigned index = 0; index < 2; ++index)
    {
        const unsigned int key = 'q' + index;
        if (button)
        {
            body.number(index == 0 ? sizeof(code) + 4 : 0, 2); /* CondActionSize, zero in the last record. */
            body.number(key << 9, 2); /* BUTTONCONDACTION KeyPress bits. */
        }
        else
        {
            body.number(0x20000); /* ClipEventKeyPress. */
            body.number(sizeof(code) + 1);
            body.byte(key);
        }
        positions[index] = body.data.size();
        for (size_t i = 0; i < sizeof(code); ++i)
        {
            body.byte(code[i]);
        }
    }
    if (!button)
    {
        body.number(0); /* End of ClipActions. */
    }
}


/* EN: Build either a named sprite with ClipActions or a DefineButton2 with
 * the same actions. Map the first and second handlers to different files.
 * RU: Собрать именованный спрайт с ClipActions или DefineButton2 с теми же
 * действиями. Сопоставить каждому обработчику свой файл. */
static void event_movie(Bytes &swf, Bytes &swd, bool button)
{
    const size_t start = movie(swf);
    swf.data.resize(start - 2);
    symbols(swd, start);
    swd.data.resize(24);
    Bytes sprite, placement;
    sprite.number(7, 2);
    sprite.number(1, 2);
    sprite.number(1 << 6, 2);
    sprite.number(0, 2);
    event_tag(swf, 39, sprite);
    placement.byte(button ? 0x26 : 0xa6); /* Character, matrix, name and optional ClipActions. */
    placement.number(1, 2);
    placement.number(button ? 8 : 7, 2);
    placement.byte(0); /* Identity matrix. */
    placement.text("actor");

    size_t positions[2];
    size_t payload = 0;
    if (button)
    {
        Bytes definition;
        definition.number(8, 2);
        definition.byte(0); /* Track as a regular button. */
        definition.number(10, 2); /* Delta from this field to BUTTONCONDACTION. */
        definition.byte(1); /* One visual child in Up state. */
        definition.number(7, 2);
        definition.number(1, 2);
        definition.byte(0); /* Identity matrix. */
        definition.byte(0); /* Identity color transform. */
        definition.byte(0); /* End of BUTTONRECORDs. */
        event_actions(definition, true, positions);
        payload = event_tag(swf, 34, definition);
        event_tag(swf, 26, placement);
    }
    else
    {
        placement.number(0, 2); /* Reserved ClipActions field. */
        placement.number(0x20000); /* AllEventFlags. */
        event_actions(placement, false, positions);
        payload = event_tag(swf, 26, placement);
    }
    swf.number(1 << 6, 2);
    swf.number(0, 2);
    for (unsigned i = 0; i < 4; ++i)
    {
        swf.data[4 + i] = (unsigned char)(swf.data.size() >> (8 * i));
    }
    for (unsigned index = 0; index < 2; ++index)
    {
        const unsigned unit = index + 7;
        swd.number(0);
        swd.number(unit);
        swd.number(0);
        swd.text(index == 0 ? "First.as" : "Second.as");
        swd.text("true;\nfalse;\n");
        for (unsigned line = 1; line <= 2; ++line)
        {
            swd.number(1);
            swd.number(unit);
            swd.number(line);
            swd.number((unsigned long)(payload + positions[index] + (line - 1) * 6));
        }
    }
    swd.number(0xffffffffUL);
}


/* EN: Test actual key dispatch in an independent imported SWF with late SWD.
 * RU: Проверить доставку клавиш в отдельном SWF с поздним подключением SWD. */
static void event_sources(FVM_Runtime *runtime, FVM_ExecutionMode mode, bool button)
{
    Bytes swf, swd;
    event_movie(swf, swd, button);
    FVM_Context *context = 0;
    check_timeline(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
                   fvm_execution_set_mode(context, mode, 0) == FVM_OK, "prepare context for authored KeyPress");
    FVM_Object *root = pin_import(context, swf);
    check_timeline(fvm_movieclip_advance(context, root, 1) == FVM_OK &&
                   fvm_debug_load_swd(context, swf.data.begin(), swf.data.size(), swd.data.begin(), swd.data.size()) ==
                       FVM_OK, "attach SWD after placing the input target");
    TimelineProbe probe = {0, mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        FVM_CRASH_ENGINE_JIT : FVM_CRASH_ENGINE_INTERPRETER};
    check_timeline(fvm_debug_set_breakpoint_handler(context, timeline_stop, &probe) == FVM_OK &&
                   fvm_debug_set_source_breakpoint(context, 8, 1, 1) == FVM_OK, "set point in the second handler");
    check_timeline(fvm_movieclip_dispatch_key_press(context, root, 'q') == FVM_OK && !probe.stops,
                   "the first input handler must run through");
    check_timeline(fvm_movieclip_dispatch_key_press(context, root, 'r') == FVM_OK && probe.stops == 2,
                   button ? "the second button handler must stop and step" : "the second clip handler must stop and step");
    fvm_context_destroy(context);
}
