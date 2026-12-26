/* Copyright (c) 2026 bhgv
 * EN: Play actionless DefineButton and DefineButton2 with SWF 9 input and rendering.
 * RU: Проверить DefineButton и DefineButton2 без действий через ввод и отрисовку SWF 9.
 */
#include "swf_button_fixture.hpp"
#include "avm2_fixture.hpp"
#include "../src/avm1/display_property_ids.h"
#include "../src/avm2/host_bindings.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "../src/swf/format_constants.h"
#include "flashvm/standard.h"
#include "flashvm/swf.h"
#include "../src/standard/movieclip_state.hpp"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/mouse.h"
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>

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


/* EN: Declare a sealed button subclass whose constructor announces each instance.
 * RU: Объявить класс кнопки, конструктор которого сообщает о каждом экземпляре. */
Bytes button_class(const char *base)
{
    const unsigned char prefix[] = {0, 0, 0, 0, 0, 16, 0, 46, 0, 1, 1, 1, 6};
    avm2_test::Bytes abc(prefix, prefix + sizeof(prefix));
    avm2_test::string(abc, "flash.display");
    avm2_test::string(abc, base);
    avm2_test::string(abc, "BoundButton");
    avm2_test::string(abc, "trace");
    avm2_test::string(abc, "button constructor");
    const unsigned char declarations[] = {
        3, 0x16, 1, 0x16, 0, 1,       /* Package namespaces and empty namespace set. */
        4, 7, 1, 2, 7, 2, 3, 7, 2, 4, /* QNames for the base, subclass, and trace. */
        3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, /* Three signatures. */
        0, 1,                          /* No metadata, one class. */
        2, 1, 1, 0, 0, 0,             /* Instance: class 2, base 1, init method 0. */
        1, 0,                          /* Static initializer, no static traits. */
        1, 2, 1, 2, 4, 1, 0,         /* Script initializer and class slot. */
        3
    };
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char init[] = {0xd0, 0x30, 0xd0, 0x49, 0, 0x5d, 3, 0x2c, 5, 0x4f, 3, 1, 0x47};
    const unsigned char statics[] = {0x47};
    const unsigned char activate[] = {
        0xd0, 0x30, 0xd0, 0x60, 1, 0x30, 0x60, 1, 0x58, 0, 0x1d, 0x68, 2, 0x47
    };
    avm2_test::body(abc, 0, 2, 1, 2, 3, init, sizeof(init));
    avm2_test::body(abc, 1, 0, 1, 2, 2, statics, sizeof(statics));
    avm2_test::body(abc, 2, 2, 1, 0, 2, activate, sizeof(activate));
    Bytes result;
    result.assign(&abc[0], &abc[0] + abc.size());
    return result;
}


/* EN: Add a second eager script creating the exported button once its symbol is visible.
 * RU: Добавить скрипт, создающий экспортированную кнопку после публикации символа. */
Bytes create_button()
{
    const unsigned char prefix[] = {0, 0, 0, 0, 0, 16, 0, 46, 0, 1, 1, 1, 2};
    avm2_test::Bytes abc(prefix, prefix + sizeof(prefix));
    avm2_test::string(abc, "BoundButton");
    const unsigned char declarations[] = {2, 0x16, 0, 1, 2, 7, 1, 1,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1};
    abc.insert(abc.end(), declarations, declarations + sizeof(declarations));
    const unsigned char code[] = {0xd0, 0x30, 0x60, 1, 0x42, 0, 0x29, 0x47};
    avm2_test::body(abc, 0, 1, 1, 0, 1, code, sizeof(code));
    Bytes result;
    result.assign(&abc[0], &abc[0] + abc.size());
    return result;
}


/* EN: Replace red with another primary color in a legacy RGB transform.
 * RU: Заменить красный другим основным цветом в старом преобразовании RGB. */
void legacy_color(Bytes &colors, long green, long blue)
{
    Bits transform;
    transform.put(1, 1);
    transform.put(0, 1);
    transform.put(9, 4);
    transform.put(-255, 9);
    transform.put(green, 9);
    transform.put(blue, 9);
    append(colors, transform.b);
}


/* EN: Build one AS3 frame with a mask and distinct drawing and hit geometry.
 * RU: Собрать кадр AS3 с маской и отдельной геометрией отрисовки и попадания. */
Bytes button_movie(bool actions, const char *base = 0, unsigned int id = 4, const Bytes *compiled = 0,
    bool extended = true)
{
    Bytes tags, records, button, empty;
    button_as3_header(tags);
    tag(tags, 32, tile(1, 0));
    tag(tags, 32, tile(2, 1));
    tag(tags, 32, tile(3, 2));
    child(records, FVM_SWF_BUTTON_UP, 1, 0, extended);
    child(records, FVM_SWF_BUTTON_OVER, extended ? 2 : 1, 0, extended);
    child(records, FVM_SWF_BUTTON_DOWN, extended ? 3 : 1, 0, extended);
    child(records, FVM_SWF_BUTTON_HIT, 1, 80, extended);
    records.push_back(0);
    u16(button, 4);
    if (extended)
    {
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
    }
    else
    {
        append(button, records);
        if (actions)
        {
            button.push_back(0x06); /* AVM1 ActionPlay. */
        }
        button.push_back(FVM_SWF_BUTTON_ACTION_END);
        tag(tags, FVM_SWF_DEFINE_BUTTON, button);
        Bytes transforms;
        u16(transforms, 4);
        transforms.push_back(0);
        legacy_color(transforms, 255, 0);
        legacy_color(transforms, 0, 255);
        transforms.push_back(0);
        tag(tags, FVM_SWF_DEFINE_BUTTON_CXFORM, transforms);
    }
    if (base)
    {
        tag(tags, 82, compiled ? *compiled : button_class(base));
        const char name[] = "BoundButton";
        Bytes binding;
        u16(binding, 1);
        u16(binding, id);
        text(binding, name);
        tag(tags, 76, binding);
        tag(tags, 82, create_button());
    }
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


/* EN: Build a source or hand-assembled button subclass with no SymbolClass record.
 * RU: Собрать класс кнопки из исходника либо ABC без записи SymbolClass. */
Bytes unbound_movie(const Bytes *compiled)
{
    Bytes tags, empty;
    button_as3_header(tags);
    tag(tags, 82, compiled ? *compiled : button_class("SimpleButton"));
    tag(tags, 82, create_button());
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


/* EN: Read exposed states through AVM2 display binding and check identity
 * across collection. Replace a visual slot and clear the hit geometry.
 * RU: Прочитать состояния через свойства AVM2 и сверить их после сборки
 * мусора. Заменить видимое состояние и очистить геометрию попадания. */
void verify_states(FVM_Context *context, FVM_Object *root, FVM_Object *button)
{
    FVM_ExecutionWorkScope work(context);
    const char *names[] = {"upState", "overState", "downState", "hitTestState"};
    FVM_Value slots[4], name, value;
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        fvm_value_string(&name, names[i]);
        expect(fvm_avm2::has_display_property(button, name, false, FVM_SWF_VERSION_9) &&
            fvm_avm2::get_display_property(context, button, name, false, work, slots[i], FVM_SWF_VERSION_9) == FVM_OK &&
            slots[i].type == FVM_VALUE_OBJECT, "expose each authored state as a DisplayObject");
    }
    expect(fvm_gc_collect(context, 0) == FVM_OK, "collect with inactive states");
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        fvm_value_string(&name, names[i]);
        expect(fvm_avm2::get_display_property(context, button, name, false, work, value, FVM_SWF_VERSION_9) == FVM_OK &&
            value.type == FVM_VALUE_OBJECT && value.object == slots[i].object, "retain state identity across collection");
    }
    fvm_value_string(&name, "overState");
    expect(fvm_avm2::set_display_property(context, button, name, false, slots[0], FVM_SWF_VERSION_9) == FVM_OK &&
        fvm_avm2::get_display_property(context, button, name, false, work, value, FVM_SWF_VERSION_9) == FVM_OK &&
        value.type == FVM_VALUE_OBJECT && value.object == slots[0].object &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 8, 8) == FVM_OK,
        "display the replacement on hover");
    FVM_Value current;
    expect(fvm_movieclip_get_action_property(context, button, FVM_AVM1_PROPERTY_CURRENT_FRAME, &current) == FVM_OK &&
        current.type == FVM_VALUE_NUMBER && current.number == FVM_BUTTON_OVER_FRAME,
        "keep native button state after assignment");
    unsigned char rgba[24 * 16 * 4] = {0};
    FVM_RasterSurface surface = {rgba, 24, 16, 24 * 4};
    const FVM_Result drawn = fvm_movieclip_render(context, root, &surface);
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    const unsigned char *pixel = rgba + (8 * 24 + 8) * 4;
    expect(drawn == FVM_OK && pixel[0] == 255 && !pixel[1] && !pixel[2] && pixel[3] == 255,
        "render the replacement state's original red artwork");
#else
    expect(drawn == FVM_UNSUPPORTED, "allow the headless build without rasterization");
#endif
    fvm_value_string(&name, "hitTestState");
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_NULL;
    expect(fvm_avm2::set_display_property(context, button, name, false, value, FVM_SWF_VERSION_9) == FVM_OK &&
        fvm_avm2::get_display_property(context, button, name, false, work, value, FVM_SWF_VERSION_9) == FVM_OK &&
        value.type == FVM_VALUE_NULL &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 8, 8) == FVM_OK,
        "clear authored hit geometry");
    state(context, root, button, FVM_BUTTON_UP_FRAME);
}


/* EN: Measure process CPU time per MOVE while alternating inside and outside
 * the hit area of the placed button in the selected execution mode.
 * RU: Измерить процессорное время на MOVE при чередовании точки внутри
 * и вне области попадания в выбранном режиме исполнения. */
void pointer_benchmark(FVM_Context *context, FVM_ExecutionMode mode)
{
    const unsigned moves = 10000;
    const std::clock_t start = std::clock();
    for (unsigned i = 0; i < moves; ++i)
    {
        expect(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, i % 2 ? 18 : 8, 8) == FVM_OK,
            "dispatch the measured pointer transitions");
    }
    const std::clock_t end = std::clock();
    expect(start != std::clock_t(-1) && end >= start, "read the process CPU clock");
    std::printf("Mode %d: %.2f microseconds CPU per MOVE (%u moves)\n", mode,
        1e6 * (end - start) / (static_cast<double>(CLOCKS_PER_SEC) * moves), moves);
}


/* EN: Exercise regular mouse dispatch, including drag, mask and disabled paths.
 * RU: Проверить обычный ввод мыши, перетаскивание, маску и отключённую кнопку. */
void verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes *compiled, bool benchmark, bool extended)
{
    FVM_Context *context = 0;
    expect(fvm_context_create(runtime, &context) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK, "create the selected engine");
    FVM_Object *root = 0;
    const Bytes linked = button_movie(false, "SimpleButton", 4, compiled, extended);
    const Bytes wrong_base = button_movie(false, "MovieClip");
    const Bytes wrong_root = button_movie(false, "SimpleButton", 0);
    FVM_SWFInfo info;
    info.struct_size = sizeof(info);
    expect(fvm_swf_inspect(&wrong_base[0], wrong_base.size(), &info) == FVM_INVALID_ARGUMENT &&
        fvm_swf_inspect(&wrong_root[0], wrong_root.size(), &info) == FVM_INVALID_ARGUMENT,
        "enforce SymbolClass dictionary and document base types");
    const avm2_test::Bytes image(linked.begin(), linked.end());
    avm2_test::Trace output;
    expect(avm2_test::first_frame(image, output, context) == FVM_OK,
        "load and advance SWF 9 with an authored button subclass");
    const char *announcement = compiled ? "7" : "button constructor";
    expect(output.lines.size() == 2 && output.lines[0] == announcement &&
        output.lines[1] == announcement, "construct both placed and scripted button instances");
    root = output.root;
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
    if (benchmark)
    {
        pointer_benchmark(context, mode);
    }
    verify_states(context, root, button.object);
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
    const Bytes with_actions = button_movie(true, 0, 4, 0, extended);
    expect(fvm_load_memory(context, &with_actions[0], with_actions.size()) == FVM_UNSUPPORTED,
        "reject AVM1 actions in both authored button layouts");
    const Bytes unbound = unbound_movie(compiled);
    const avm2_test::Bytes standalone(unbound.begin(), unbound.end());
    avm2_test::Trace constructed;
    expect(avm2_test::first_frame(standalone, constructed, context) == FVM_OK &&
        constructed.lines.size() == 1 && constructed.lines[0] == announcement,
        "construct an unbound SimpleButton subclass through its native super");
    fvm_context_destroy(context);
}
}


/* EN: Run the fixture with an optional DoABC payload or the pointer timing flag.
 * RU: Выполнить проверку с необязательным DoABC или флагом замера ввода. */
int main(int argc, char **argv)
{
    expect(argc == 1 || argc == 2, "expected an optional DoABC file or --pointer-benchmark");
    const bool benchmark = argc == 2 && std::strcmp(argv[1], "--pointer-benchmark") == 0;
    const bool external = argc == 2 && !benchmark;
    Bytes compiled;
    if (external)
    {
        std::ifstream input(argv[1], std::ios::binary);
        avm2_test::Bytes bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        expect(bytes.size() > 5, "read the compiled DoABC payload");
        compiled.assign(&bytes[0], &bytes[0] + bytes.size());
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    expect(fvm_config_init(&config) == FVM_OK && fvm_runtime_create(&config, &runtime) == FVM_OK,
        "create a FlashVM runtime");
    const Bytes *payload = external ? &compiled : 0;
    verify(runtime, FVM_EXECUTION_INTERPRETER, payload, benchmark, true);
    verify(runtime, FVM_EXECUTION_JIT, payload, benchmark, true);
    verify(runtime, FVM_EXECUTION_INTERPRETER, payload, false, false);
    verify(runtime, FVM_EXECUTION_JIT, payload, false, false);
    fvm_runtime_destroy(runtime);
}
