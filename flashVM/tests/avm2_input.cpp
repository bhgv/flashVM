/* Copyright (c) 2026 bhgv
 * EN: Compare SWF 9 input and display lifetime traces across both engines.
 * RU: Сравнить события ввода и жизненного цикла SWF 9 в обоих режимах.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/graphics.hpp"
#include "../src/avm2/input_target.hpp"
#include "../src/avm2/loader_state.hpp"
#include "../src/avm2/pointer_bounds.h"
#include "../src/avm2/stage.hpp"
#include "../src/core/execution_work_scope.hpp"
#include "flashvm/clip_actions.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/keyboard.h"
#include "flashvm/mouse.h"
#include "flashvm/stage.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace
{
using namespace avm2_test;

const unsigned char BlankSwf[] = {'F', 'W', 'S', 9, 24, 0, 0, 0, 8, 0, 0, 12, 1, 0,
    0x44, 0x11, 8, 0, 0, 0, 0x40, 0, 0, 0}; /* Minimal SWF document with one empty frame. */

const char *const InputTrace[] = {
    "class|demo::InputMovie|flash.display::MovieClip|true|true", "missing|1065",
    "mask|true", "focus-event|focusIn|true|false|3", "focus-event|focusOut|true|true|3",
    "focus-event|focusIn|false|false|3", "focus-event|focusOut|false|false|3", "focus-event|focusIn|true|true|3",
    "focus|true", "probe|28|15|true|true", "related|true|true", "local|32",
    "keyDown|65|97|true|true|3", "masked|true", "over|true", "move|false|3", "focus-event|focusOut|true|false|3",
    "capture|1|true|true", "down|36|22|8|12|true|true|true", "wheel|-3|true", "up|false", "click|2",
    "bubble|3|true",
    "out|true", "move|true|2", "keyUp|65|97|true|false|2", "capture|1|false|true"
}; /* Expected trace of the real host transitions and a script-created event. */

const char *const ScriptTrace[] = {
    "added|a|true|3", "addedToStage|branch|true|2", "addedToStage|leaf|true|2",
    "removed|a|true|3", "added|b|true|3",
    "removed|b|true|3", "removedFromStage|branch|true|2", "removedFromStage|leaf|true|2",
    "detached|true", "added|a|true|3", "addedToStage|branch|true|2", "addedToStage|leaf|true|2",
    "added|b|true|3", "removed|a|false|3", "redirect|true|true"
}; /* Expected synchronous edits, including reparenting from a listener. */

const char *const AuthoredTrace[] = {
    "added|true|3|1", "addedToStage|true|2", "enterFrame|1",
    "removed|true|3|0", "removedFromStage|true|2", "enterFrame|0"
}; /* Expected placement and removal, with the old child gone before ENTER_FRAME. */

const char *const LoaderTrace[] = {
    "loader-added|true", "loader-init|1", "loader-removed|true", "loader-stage|true", "loader-unload|true",
    "loader-detached|true|true"
}; /* Expected display events around the existing LoaderInfo notifications. */


const char *const HitAreaTrace[] = {
    "hit-area|true", "hit-area|true", "stage|true", "button|38",
    "stage|true", "button|63", "stage|true", "button|4"
}; /* Expected misses, moved hit geometry and the restored native painted bounds. */


const char *const FilterTrace[] = {
    "filter|2|b|d|true|true", "empty|0", "scope|10", "caught|1009", "string|7", "math|4",
    "press|b|4", "press|-|74", "press|d|4"
}; /* Pointer targets and positions produced from the E4X selection. */


const char *const FocusTrace[] = {
    "change|first|second|true|true|true", "press|second|first",
    "change|first|second|true|true|true", "focusOut|first|second", "focusIn|second|first", "press|second|second",
    "change|second|-|true|true|true", "focusOut|second|-", "press|stage|-",
    "change|stage|first|true|true|true", "focusIn|first|-", "press|first|first",
    "change|first|second|true|true|true", "focusOut|first|other", "focusIn|other|first", "press|second|other"
}; /* Expected press, veto, focus, clearing and explicit listener redirection. */


const char *const RollTrace[] = {
    "rollOver|A|stage|true", "rollOver|left|stage|true",
    "rollOut|left|right|true", "rollOver|right|left|true",
    "rollOut|right|far|true", "rollOut|A|far|true", "rollOver|B|right|true", "rollOver|far|right|true",
    "rollOut|far|stage|true", "rollOut|B|stage|true"
}; /* Crossing siblings only visits branches outside their common ancestor. */


const char *const DoubleTrace[] = {
    "default|true|true|true",
    "left|mouseDown|true", "left|mouseUp|true", "left|click|true",
    "left|mouseDown|true", "left|mouseUp|true", "left|doubleClick|true", "bubble|left|true", "clone|true",
    "right|mouseDown|true", "right|mouseUp|true", "right|click|true",
    "right|mouseDown|true", "right|mouseUp|true", "right|click|true",
    "left|mouseDown|true", "left|mouseUp|true", "left|click|true",
    "left|mouseDown|true", "right|mouseUp|true",
    "left|mouseDown|true", "left|mouseUp|true", "left|click|true"
}; /* The same pair on a disabled sibling produces two ordinary clicks. */


/* EN: Serve the fixture child from an immutable in-memory mount.
 * RU: Выдать SWF потомка из неизменяемого монтирования в памяти. */
FVM_Result read_child(const char *base, const char *name, FVM_SWFLibrarySource *out, void *)
{
    if (std::strcmp(base, "/fixture/root.swf") || std::strcmp(name, "fixture.swf"))
    {
        return FVM_NOT_FOUND;
    }
    out->bytes = BlankSwf;
    out->size = sizeof(BlankSwf);
    out->location = "/fixture/fixture.swf";
    return FVM_OK;
}


/* EN: Check import flags, stable identity and invalid flags even with a cached root.
 * RU: Проверить флаги импорта, идентичность корня и проверку флагов при готовом корне. */
bool canonical(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Object *first = 0, *second = 0;
    const bool passed = fvm_load_memory(context, BlankSwf, sizeof(BlankSwf)) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK &&
        fvm_swf_root_ex(context, FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &first) == FVM_OK &&
        fvm_swf_root(context, &second) == FVM_OK && first && first == second &&
        fvm_swf_root_ex(context, ~FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &second) == FVM_INVALID_ARGUMENT && !second;
    fvm_context_destroy(context);
    return passed;
}


/* EN: Attach a native interactive test clip beneath an already rooted parent.
 * RU: Прикрепить интерактивный тестовый клип к удерживаемому родителю. */
FVM_Object *pointer_child(FVM_Context *context, FVM_Object *parent, const char *name, int depth)
{
    FVM_Value args[2], child;
    fvm_value_string(args, name);
    fvm_value_number(args + 1, depth);
    if (fvm_object_call(context, parent, "createEmptyMovieClip", 2, args, &child) != FVM_OK ||
        child.type != FVM_VALUE_OBJECT)
    {
        return 0;
    }
    fvm_avm2::mark_display(child.object, fvm_avm2::NativeSprite);
    return child.object;
}


/* EN: Draw one filled test rectangle through the native Graphics entries.
 * RU: Нарисовать тестовый прямоугольник нативными операциями Graphics. */
bool pointer_paint(FVM_Object &clip, double width)
{
    FVM_Value color, method, rect[4], out;
    fvm_value_number(&color, 0xff4040);
    fvm_value_string(&method, "drawRect");
    fvm_value_number(rect, 0);
    fvm_value_number(rect + 1, 0);
    fvm_value_number(rect + 2, width);
    fvm_value_number(rect + 3, 20);
    return fvm_avm2::call_native_pen(clip, "beginFill", 1, &color, out) == FVM_OK &&
        fvm_avm2::draw_graphics_shape(clip, method, rect, out) == FVM_OK &&
        fvm_avm2::call_native_pen(clip, "endFill", 0, 0, out) == FVM_OK;
}


/* EN: Inspect the native target without delivering guest events.
 * RU: Проверить нативную цель без доставки событий гостю. */
bool pointer_at(FVM_Context *context, FVM_Object &stage, double x, FVM_Object *expected)
{
    FVM_Object *target = 0;
    FVM_ExecutionWorkScope work(context);
    return fvm_avm2::pointer_target(stage, x, 10, work, target) == FVM_OK && target == expected;
}


/* EN: Reject a front subtree before looking at its overflowing child, then
 * verify moving the group and clearing its envelope keep painter order.
 * RU: Отсечь переднее поддерево до проверки выступающего потомка. Проверить
 * порядок попадания после переноса группы и снятия ограничения. */
bool pointer_bounds(FVM_Runtime *runtime)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Object *root = 0, *stage = 0;
    const bool ready = fvm_load_memory(context, BlankSwf, sizeof(BlankSwf)) == FVM_OK &&
        fvm_standard_install(context) == FVM_OK && fvm_swf_root(context, &root) == FVM_OK &&
        fvm_avm2::main_stage(context, true, stage) == FVM_OK && stage;
    FVM_Object *back = ready ? pointer_child(context, root, "back", 0) : 0;
    FVM_Object *group = back ? pointer_child(context, root, "group", 1) : 0;
    FVM_Object *front = group ? pointer_child(context, group, "front", 0) : 0;
    FVM_Value local[4], shift;
    fvm_value_number(local, 0);
    fvm_value_number(local + 1, 0);
    fvm_value_number(local + 2, 20);
    fvm_value_number(local + 3, 20);
    fvm_value_number(&shift, 40);
    bool passed = front && pointer_paint(*back, 130) && pointer_paint(*front, 30) &&
        fvm_object_set(context, group, "_x", &shift) == FVM_OK &&
        pointer_at(context, *stage, 65, front) &&
        fvm_avm2_set_pointer_bounds(context, group, local) == FVM_OK &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        pointer_at(context, *stage, 60, front) && pointer_at(context, *stage, 65, back);
    fvm_value_number(&shift, 70);
    passed = passed && fvm_object_set(context, group, "_x", &shift) == FVM_OK &&
        pointer_at(context, *stage, 60, back) && pointer_at(context, *stage, 85, front) &&
        pointer_at(context, *stage, 95, back) &&
        fvm_avm2_set_pointer_bounds(context, group, 0) == FVM_OK && pointer_at(context, *stage, 95, front);
    fvm_context_destroy(context);
    return passed;
}


/* EN: Inject an authored sprite's placement, move and removal around ShowFrame.
 * RU: Добавить размещение, изменение и удаление авторского спрайта между ShowFrame. */
Bytes author(const Bytes &compiled)
{
    if (compiled.size() < 15 || std::memcmp(&compiled[0], "FWS\x09", 4) != 0)
    {
        return Bytes();
    }
    const size_t start = 8 + (5 + 4 * (compiled[8] >> 3) + 7) / 8 + 4;
    if (start > compiled.size() || compiled[start - 2] != 1 || compiled[start - 1])
    {
        return Bytes();
    }
    size_t cursor = start;
    while (compiled.size() - cursor >= 2)
    {
        const size_t pos = cursor;
        const unsigned int header = compiled[cursor] | (compiled[cursor + 1] << 8);
        cursor += 2;
        size_t length = header & 63U;
        if (length == 63)
        {
            if (compiled.size() - cursor < 4)
            {
                return Bytes();
            }
            length = 0;
            for (unsigned int i = 0; i < 4; ++i)
            {
                length |= static_cast<size_t>(compiled[cursor++]) << (8 * i);
            }
        }
        if (length > compiled.size() - cursor || !(header >> 6))
        {
            return Bytes();
        }
        if ((header >> 6) == 1)
        {
            Bytes image(compiled.begin(), compiled.begin() + pos);
            image[start - 2] = 3;
            const unsigned char sprite[] = {41, 0, 1, 0, 0x40, 0, 0, 0};
            const unsigned char place[] = {0x06, 1, 0, 41, 0, 0};
            const unsigned char move[] = {0x01, 1, 0};
            const unsigned char remove[] = {1, 0};
            tag(image, 39, sprite, sizeof(sprite));
            tag(image, 26, place, sizeof(place));
            tag(image, 1);
            tag(image, 26, move, sizeof(move));
            tag(image, 1);
            tag(image, 28, remove, sizeof(remove));
            tag(image, 1);
            tag(image, 0);
            for (size_t i = 0; i < 4; ++i)
            {
                image[4 + i] = static_cast<unsigned char>(image.size() >> (8 * i));
            }
            return image;
        }
        cursor += length;
    }
    return Bytes();
}


/* EN: Drive the public input routes used by SDL and embedders, including a redraw request.
 * RU: Выполнить ввод через общие точки SDL и встраивания, включая запрос перерисовки. */
bool input_ok(FVM_Result result, const char *step)
{
    if (result != FVM_OK)
    {
        std::fprintf(stderr, "Input %s returned %d\n", step, result);
    }
    return result == FVM_OK;
}


/* EN: Deliver keyboard and pointer changes to a started fixture, collecting during a press.
 * RU: Доставить ввод запущенному фильму и собрать мусор между нажатием и отпусканием. */
bool input(FVM_Context *context)
{
    FVM_KeyboardState state = {};
    state.struct_size = sizeof(state);
    state.last_code = 'A';
    state.last_ascii = 'a';
    state.down['A'] = state.down[FVM_KEY_CONTROL] = 1;
    int redraw = 0;
    if (!input_ok(fvm_stage_take_update(context, &redraw), "clear startup redraw") ||
        !input_ok(fvm_input_dispatch_key_listeners(context, &state, 1), "key down") ||
        !input_ok(fvm_stage_take_update(context, &redraw), "keyboard redraw") ||
        !input_ok(redraw ? FVM_OK : FVM_NOT_FOUND, "keyboard redraw request") ||
        !input_ok(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 190, 150), "move to Stage") ||
        !input_ok(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 63, 20), "move outside mask") ||
        !input_ok(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 30, 20), "move to Sprite") ||
        !input_ok(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 36, 22), "press") ||
        !input_ok(fvm_stage_take_update(context, &redraw), "redraw") ||
        !input_ok(redraw ? FVM_OK : FVM_NOT_FOUND, "redraw request") ||
        !input_ok(fvm_gc_collect(context, 0), "GC during press") ||
        !input_ok(fvm_input_dispatch_mouse_wheel(context, -3, 36, 22), "wheel") ||
        !input_ok(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 36, 22), "release") ||
        !input_ok(fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 36, 22), "move to panel"))
    {
        return false;
    }
    state.down['A'] = 0;
    return fvm_input_dispatch_keyboard(context, &state, 0) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 36, 22) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 190, 150) == FVM_OK;
}


/* EN: Drive both input entry points used by the desktop player.
 * RU: Доставить события через обе точки входа настольного плеера. */
bool focus(FVM_Context *context, FVM_Object *root)
{
    const int points[][2] = {{62, 16}, {64, 16}, {160, 90}, {14, 14}, {66, 16}};
    for (size_t i = 0; i < sizeof(points) / sizeof(*points); ++i)
    {
        if (fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, points[i][0], points[i][1]) != FVM_OK ||
            fvm_movieclip_dispatch_input(context, root, FVM_CLIP_EVENT_MOUSE_DOWN) != FVM_OK ||
            fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, points[i][0], points[i][1]) != FVM_OK ||
            fvm_movieclip_dispatch_input(context, root, FVM_CLIP_EVENT_MOUSE_UP) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}


/* EN: Press the original paint, old and new hit geometry, then restored paint.
 * RU: Нажать на исходный рисунок, старую и новую область, затем на восстановленный рисунок. */
bool hit_area(FVM_Context *context)
{
    const int points[] = {14, 48, 48, 73, 73, 14};
    for (size_t i = 0; i < sizeof(points) / sizeof(*points); ++i)
    {
        if (fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, points[i], 14) != FVM_OK ||
            fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, points[i], 14) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}


/* EN: Move across siblings, a different branch and the bare Stage.
 * RU: Переместить указатель между соседями, в другую ветвь и обратно на Stage. */
bool roll(FVM_Context *context)
{
    const int points[][2] = {{180, 140}, {8, 8}, {33, 8}, {81, 8}, {180, 140}};
    for (size_t i = 0; i < sizeof(points) / sizeof(*points); ++i)
    {
        if (fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, points[i][0], points[i][1]) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}


/* EN: Probe each selected shape and the gap left by the rejected XML item.
 * RU: Проверить обе выбранные фигуры и промежуток, оставленный исключённым узлом XML. */
bool filter_press(FVM_Context *context)
{
    const int positions[] = {54, 74, 94};
    for (size_t i = 0; i < sizeof(positions) / sizeof(*positions); ++i)
    {
        if (fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, positions[i], 12) != FVM_OK ||
            fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, positions[i], 12) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}


/* EN: Deliver pairs on both targets and verify a mismatched release breaks a pair.
 * RU: Доставить пары обеим целям и проверить, что отпускание у соседа разрывает пару. */
bool double_click(FVM_Context *context)
{
    const int origins[] = {14, 14, 84, 84, 14, 14, 14};
    const int releases[] = {14, 14, 84, 84, 14, 84, 14};
    for (size_t i = 0; i < sizeof(origins) / sizeof(*origins); ++i)
    {
        if (fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, origins[i], 12) != FVM_OK ||
            fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, releases[i], 12) != FVM_OK)
        {
            return false;
        }
    }
    return true;
}


/* EN: Exercise the exact double-click deadline without wall-clock delay.
 * RU: Проверить точную границу двойного щелчка без ожидания по часам. */
bool click_deadline(FVM_Runtime *runtime)
{
    using namespace fvm_avm2;
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    FVM_Object *stage = 0;
    bool passed = fvm_object_create(context, &stage) == FVM_OK;
    if (passed)
    {
        stage->resource_kind = FVM_RESOURCE_AVM2_STAGE;
        FVM_Value name, enabled;
        fvm_value_string(&name, "doubleClickEnabled");
        fvm_value_boolean(&enabled, 1);
        passed = write_input_property(*stage, input_property(name), enabled) == FVM_OK &&
            next_pointer_click(*stage, *stage, 10) == MouseClick &&
            next_pointer_click(*stage, *stage, 510) == MouseDoubleClick &&
            next_pointer_click(*stage, *stage, 600) == MouseClick &&
            next_pointer_click(*stage, *stage, 1101) == MouseClick &&
            next_pointer_click(*stage, *stage, -1) == MouseClick &&
            next_pointer_click(*stage, *stage, 1200) == MouseClick;
    }
    fvm_context_destroy(context);
    return passed;
}


/* EN: Select the driving sequence and reference trace to apply to one movie.
 * RU: Выбрать действия хоста и контрольный вывод для одного фильма. */
enum Case
{
    Input,   /* Host keyboard, pointer, focus and wheel transitions. */
    Script,  /* Synchronous mutations of the AS3 display list. */
    Authored, /* Native placement, movement and removal on a three-frame timeline. */
    Loader,   /* A VFS-backed child attach and unload. */
    Focus,    /* Native focus transfer during pointer presses. */
    Roll,     /* Pointer changes between nested interactive targets. */
    Double,   /* Pointer pairs on enabled and disabled targets. */
    HitArea,  /* Hidden replacement geometry that moves and is cleared. */
    Filter    /* AS3 display and input driven by a linked E4X selection. */
};


/* EN: Start a source-built movie through the same root import used by the desktop player.
 * RU: Запустить фильм из исходника через тот же импорт корня, что и плеер. */
FVM_Result start(FVM_Context *context, const Bytes &image, Trace &output)
{
    output.image = &image;
    output.root = 0;
    FVM_Result result = fvm_load_memory(context, &image[0], image.size());
    if (result == FVM_OK)
    {
        result = fvm_standard_install(context);
    }
    if (result == FVM_OK)
    {
        result = fvm_swf_root_ex(context, FVM_SWF_IMPORT_MUTE_ROOT_STREAMS, &output.root);
    }
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_trace_rooted(context, trace, &output, 0);
    }
    return result == FVM_OK ? fvm_movieclip_advance(context, output.root, 1) : result;
}


/* EN: Compare traces and require actual native entries when the JIT is available.
 * RU: Сравнить вывод и потребовать реальные входы в машинный код при доступном JIT. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const std::string &filename, Case kind)
{
    std::ifstream file(filename.c_str(), std::ios::binary);
    const std::istreambuf_iterator<char> first(file);
    const Bytes compiled(first, (std::istreambuf_iterator<char>()));
    const Bytes image = kind == Authored ? author(compiled) : compiled;
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        std::fprintf(stderr, "Cannot open input fixture %s\n", filename.c_str());
        return false;
    }
    Trace output;
    const bool ready = fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
        (kind != Loader || fvm_swf_set_library_reader(context, "/fixture/root.swf", read_child, 0) == FVM_OK);
    FVM_Result status = ready ? start(context, image, output) : FVM_ERROR;
    if (status == FVM_OK && ((kind == Input && !input(context)) ||
                           (kind == Focus && !focus(context, output.root)) ||
                           (kind == Roll && !roll(context)) || (kind == Double && !double_click(context)) ||
                           (kind == HitArea && !hit_area(context)) ||
                           (kind == Filter && !filter_press(context))))
    {
        status = FVM_ERROR;
    }
    if (status == FVM_OK && (kind == Authored || kind == Loader))
    {
        status = fvm_movieclip_advance(context, output.root, 2);
    }
    const char *const *traces[] = {InputTrace, ScriptTrace, AuthoredTrace,
        LoaderTrace, FocusTrace, RollTrace, DoubleTrace, HitAreaTrace, FilterTrace};
    const size_t counts[] = {sizeof(InputTrace) / sizeof(*InputTrace), sizeof(ScriptTrace) / sizeof(*ScriptTrace),
        sizeof(AuthoredTrace) / sizeof(*AuthoredTrace), sizeof(LoaderTrace) / sizeof(*LoaderTrace),
        sizeof(FocusTrace) / sizeof(*FocusTrace), sizeof(RollTrace) / sizeof(*RollTrace),
        sizeof(DoubleTrace) / sizeof(*DoubleTrace), sizeof(HitAreaTrace) / sizeof(*HitAreaTrace),
        sizeof(FilterTrace) / sizeof(*FilterTrace)};
    const char *const *expected = traces[kind];
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    const bool passed = status == FVM_OK && output.lines == std::vector<std::string>(expected, expected + counts[kind]) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
                  !stats.native_entries && stats.interpreter_entries);
    if (passed)
    {
        std::printf("%s mode %d, %s, %lu native entries\n", filename.c_str(), mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "%s mode %d failed with %d\n", filename.c_str(), mode, status);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Check canonical identity and optionally verify the source-built fixture directory.
 * RU: Проверить идентичность корня и при наличии каталога запустить фильмы из исходников. */
int main(int argc, char **argv)
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (argc > 3 || fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const FVM_ExecutionMode modes[] = {FVM_EXECUTION_INTERPRETER, FVM_EXECUTION_JIT};
    const char *const names[] = {"Input", "Lifecycle", "AuthoredEvents", "LoaderEvents", "Focus", "Roll", "DoubleClick", "HitArea"};
    const char *const suffixes[] = {"-true.swf", "-false.swf"};
    bool passed = canonical(runtime) && click_deadline(runtime) && pointer_bounds(runtime);
    for (size_t i = 0; argc >= 2 && i < sizeof(modes) / sizeof(*modes); ++i)
    {
        for (size_t j = 0; j < sizeof(names) / sizeof(*names); ++j)
        {
            for (size_t k = 0; k < sizeof(suffixes) / sizeof(*suffixes); ++k)
            {
                passed = verify(runtime, modes[i], std::string(argv[1]) + "/" + names[j] + suffixes[k],
                    static_cast<Case>(j)) && passed;
            }
        }
        if (argc == 3)
        {
            for (size_t k = 0; k < sizeof(suffixes) / sizeof(*suffixes); ++k)
            {
                passed = verify(runtime, modes[i], std::string(argv[2]) + "/FilterProject" + suffixes[k], Filter) && passed;
            }
        }
    }
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
