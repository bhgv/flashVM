/* Copyright (c) 2026 bhgv
 * EN: Play actionless DefineButton2 with native SWF 9 targeting and rendering.
 * RU: Проверить DefineButton2 без действий через ввод и отрисовку SWF 9.
 */
#include "swf_button_fixture.hpp"
#include "../src/avm1/display_property_ids.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "../src/standard/movieclip_state.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/mouse.h"

namespace
{


/* EN: Stop at a failed SWF 9 playback invariant.
 * RU: Остановиться при нарушении свойства воспроизведения SWF 9. */
void expect(bool condition, const char *description)
{
    if (!condition)
    {
        std::fprintf(stderr, "%s: %s\n", __FILE__, description);
        std::exit(EXIT_FAILURE);
    }
}


/* EN: Build one AS3 frame with a mask and distinct drawing and hit geometry.
 * RU: Собрать кадр AS3 с маской и отдельной геометрией отрисовки и попадания. */
Bytes button_movie(bool actions)
{
    const unsigned char prefix[] = {0, 0, 0, 0, 0, 16, 0, 46, 0,
        1, 1, 1, 1, 1, 1, 1, /* Empty constant pools. */
        1, 0, 0, 0, 0,       /* One script initializer signature. */
        0, 0, 1, 0, 0, 1,    /* Metadata, classes, script and body count. */
        0, 0, 1, 0, 0, 1, 0x47, 0, 0}; /* returnvoid with no exceptions or traits. */
    Bytes abc;
    abc.assign(prefix, prefix + sizeof(prefix));
    Bytes tags, attributes(4), records, button, empty;
    attributes[0] = 8; /* FileAttributes.ActionScript3. */
    tag(tags, 69, attributes);
    tag(tags, 82, abc);
    tag(tags, 32, tile(1, 0));
    tag(tags, 32, tile(2, 1));
    tag(tags, 32, tile(3, 2));
    child(records, FVM_SWF_BUTTON_UP, 1, 0, true);
    child(records, FVM_SWF_BUTTON_OVER, 2, 0, true);
    child(records, FVM_SWF_BUTTON_DOWN, 3, 0, true);
    child(records, FVM_SWF_BUTTON_HIT, 1, 80, true);
    records.push_back(0);
    u16(button, 4);
    button.push_back(0);
    u16(button, actions ? (unsigned)records.size() + 2U : 0U);
    append(button, records);
    if (actions)
    {
        u16(button, 0);
        u16(button, FVM_SWF_BUTTON_RELEASE);
        button.push_back(0);
    }
    tag(tags, FVM_SWF_DEFINE_BUTTON2, button);
    Bytes mask = place(70, 1, 1, 0, 0);
    u16(mask, 2);
    tag(tags, 26, mask);
    tag(tags, 26, place(38, 2, 4, 0, 0, "button"));
    tag(tags, 1, empty);
    tag(tags, 0, empty);
    Bytes image = movie(tags, 1);
    image[3] = 9;
    return image;
}


/* EN: Check both the native state and one opaque interior pixel after input.
 * RU: Проверить нативное состояние и пиксель внутренней заливки после ввода. */
void state(FVM_Context *context, FVM_Object *root, FVM_Object *button, unsigned frame)
{
    unsigned char rgba[24 * 16 * 4] = {0};
    FVM_RasterSurface surface = {rgba, 24, 16, 24 * 4};
    FVM_Value actual;
    expect(fvm_movieclip_get_action_property(context, button, FVM_AVM1_PROPERTY_CURRENT_FRAME, &actual) == FVM_OK &&
        actual.type == FVM_VALUE_NUMBER && actual.number == frame, "match the authored button state");
    const FVM_Result drawn = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (drawn == FVM_UNSUPPORTED)
    {
        return;
    }
#endif
    expect(drawn == FVM_OK, "render the authored button");
    const unsigned char *pixel = rgba + (8 * 24 + 8) * 4;
    for (unsigned i = 0; i < 4; ++i)
    {
        expect(pixel[i] == ((i == 3 || i == frame - 1) ? 255 : 0), "match the authored state color");
    }
}


/* EN: Exercise regular mouse dispatch, including drag, mask and disabled paths.
 * RU: Проверить обычный ввод мыши, перетаскивание, маску и отключённую кнопку. */
void verify(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    FVM_Context *context = 0;
    expect(fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK, "create the selected engine");
    FVM_Object *root = 0;
    const Bytes image = button_movie(false);
    expect(fvm_standard_install(context) == FVM_OK &&
        fvm_load_memory(context, &image[0], image.size()) == FVM_OK &&
        fvm_swf_root(context, &root) == FVM_OK && root &&
        fvm_movieclip_advance(context, root, 1) == FVM_OK, "load and advance SWF 9 with a button");
    FVM_Value button;
    expect(fvm_object_get(context, root, "button", &button) == FVM_OK &&
        button.type == FVM_VALUE_OBJECT, "resolve the named button");
    state(context, root, button.object, FVM_BUTTON_UP_FRAME);
    struct Step
    {
        FVM_MouseEventType type; /* Host pointer transition. */
        unsigned x;             /* Stage pixel at y=8. */
        unsigned frame;         /* Expected state frame. */
    };
    const Step steps[] = {
        {FVM_MOUSE_EVENT_MOVE, 2, FVM_BUTTON_UP_FRAME},
        {FVM_MOUSE_EVENT_MOVE, 18, FVM_BUTTON_UP_FRAME},
        {FVM_MOUSE_EVENT_MOVE, 8, FVM_BUTTON_OVER_FRAME},
        {FVM_MOUSE_EVENT_DOWN, 8, FVM_BUTTON_DOWN_FRAME},
        {FVM_MOUSE_EVENT_MOVE, 18, FVM_BUTTON_UP_FRAME},
        {FVM_MOUSE_EVENT_MOVE, 8, FVM_BUTTON_DOWN_FRAME},
        {FVM_MOUSE_EVENT_UP, 8, FVM_BUTTON_OVER_FRAME},
        {FVM_MOUSE_EVENT_DOWN, 8, FVM_BUTTON_DOWN_FRAME},
        {FVM_MOUSE_EVENT_UP, 18, FVM_BUTTON_UP_FRAME}
    };
    for (size_t i = 0; i < sizeof(steps) / sizeof(*steps); ++i)
    {
        expect(fvm_input_dispatch_mouse(context, steps[i].type, steps[i].x, 8) == FVM_OK,
            "dispatch stage mouse input");
        state(context, root, button.object, steps[i].frame);
    }
    FVM_Value disabled;
    fvm_value_boolean(&disabled, false);
    expect(fvm_object_set(context, button.object, "enabled", &disabled) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 8, 8) == FVM_OK, "skip a disabled button");
    state(context, root, button.object, FVM_BUTTON_UP_FRAME);
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    expect(fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (mode == FVM_EXECUTION_JIT && fvm_jit_available() ? stats.native_entries && !stats.fallbacks :
         stats.interpreter_entries && !stats.native_entries), "execute the selected engine");
    std::printf("SWF 9 authored Button mode %d, %s, %lu native entries\n",
        mode, fvm_jit_backend_name(), stats.native_entries);
    const Bytes legacy = button_movie(true);
    expect(fvm_load_memory(context, &legacy[0], legacy.size()) == FVM_UNSUPPORTED,
        "reject conditional AVM1 code in AS3 buttons");
    fvm_context_destroy(context);
}
}


int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK,
        "create a FlashVM runtime");
    verify(runtime, FVM_EXECUTION_INTERPRETER);
    verify(runtime, FVM_EXECUTION_JIT);
    fvm_runtime_destroy(runtime);
}
