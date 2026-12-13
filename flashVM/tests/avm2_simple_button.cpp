/* Copyright (c) 2026 bhgv
 * EN: Assemble and run an independent SWF 9 SimpleButton state regression.
 * RU: Собрать и исполнить независимую проверку состояний SimpleButton для SWF 9.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/simple_button.hpp"
#include "../src/standard/movieclip_scene.hpp"
#include "../src/standard/movieclip_storage.hpp"
#include "../src/swf/button_constants.h"
#include "flashvm/execution_mode.h"
#include "flashvm/gc.h"
#include "flashvm/jit.h"
#include "flashvm/mouse.h"
#include "flashvm/raster.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace avm2_test;


/* EN: Identify independent public names in the fixture's constant pools.
 * RU: Идентификаторы публичных имён в константах проверки. */
enum Name
{
    MovieClip = 1, Shape, Button, Document, Graphics, Fill, Draw, EndFill,
    Add, Up, Over, Down, Hit, X, Parent, TraceName, NameCount
};


/* EN: Append a reusable bytecode block to the owned fixture buffer.
 * RU: Добавить блок байткода в собственный буфер проверки. */
template <size_t N>
void emit(Bytes &out, const unsigned char (&bytes)[N])
{
    out.insert(out.end(), bytes, bytes + N);
}


/* EN: Construct a live Shape in local and fill its 8×8 rectangle at x.
 * RU: Создать живой Shape в local и заполнить прямоугольник 8×8 в x. */
void shape(Bytes &code, unsigned char local, unsigned char color, unsigned char x)
{
    const unsigned char draw[] = {
        0x60, Shape, 0x42, 0, 0x2a, 0x63, local, 0x66, Graphics,
        0x2a, 0x2e, color, 0x4f, Fill, 1,
        0x2a, 0x24, x, 0x24, 0, 0x24, 8, 0x24, 8, 0x4f, Draw, 4,
        0x4f, EndFill, 0
    };
    emit(code, draw);
}


/* EN: Emit document construction, explicit and default button states, and a trace.
 * RU: Выпустить конструктор документа, явные состояния кнопки, умолчания и trace. */
Bytes constructor()
{
    const unsigned char start[] = {0xd0, 0x30, 0xd0, 0x49, 0};
    Bytes code(start, start + sizeof(start));
    shape(code, 1, 1, 0);
    shape(code, 2, 2, 0);
    shape(code, 3, 3, 0);
    shape(code, 4, 1, 10);
    const unsigned char create[] = {
        0x60, Button, 0xd1, 0xd2, 0x20, 0x62, 4, 0x42, 4, 0x63, 5,
        0x62, 5, 0x24, 3, 0x61, X,
        0x62, 5, 0xd3, 0x61, Down,
        0xd0, 0x62, 5, 0x4f, Add, 1,
        0x5d, TraceName,
        0x62, 5, 0x66, Up, 0xd1, 0xac,
        0x62, 5, 0x66, Over, 0xd2, 0xac,
        0x62, 5, 0x66, Down, 0xd3, 0xac,
        0x62, 5, 0x66, Hit, 0x62, 4, 0xac,
        0xd1, 0x66, Parent, 0x62, 5, 0xac,
        0x62, 4, 0x66, Parent, 0x20, 0xac,
        0x60, Button, 0x42, 0, 0x66, Hit, 0x20, 0xac,
        0x4f, TraceName, 7,
        0x47
    };
    emit(code, create);
    return code;
}


/* EN: Assemble one complete document class with three initializers and public namespace traits.
 * RU: Собрать класс документа с тремя инициализаторами и публичными именами. */
Bytes block()
{
    const unsigned char prefix[] = {0, 0, 0, 0, 0, 16, 0, 46, 0, 1, 4};
    Bytes abc(prefix, prefix + sizeof(prefix));
    u30(abc, 0xff0000);
    u30(abc, 0x00ff00);
    u30(abc, 0x0000ff);
    abc.push_back(1);
    const char *names[] = {"MovieClip", "Shape", "SimpleButton", "ButtonTest", "graphics",
        "beginFill", "drawRect", "endFill", "addChild", "upState", "overState",
        "downState", "hitTestState", "x", "parent", "trace", "flash.display"};
    u30(abc, sizeof(names) / sizeof(*names) + 1U);
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        string(abc, names[i]);
    }
    const unsigned char spaces[] = {3, 0x16, NameCount, 0x16, 0, 1, NameCount};
    emit(abc, spaces);
    for (unsigned char i = MovieClip; i < NameCount; ++i)
    {
        const unsigned char qualified[] = {7, static_cast<unsigned char>(i <= Button ? 1 : 2), i};
        emit(abc, qualified);
    }
    const unsigned char declarations[] = {
        3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, /* Constructor, cinit and script. */
        0, 1, Document, MovieClip, 1, 0, 0, 0,   /* Sealed class extending MovieClip. */
        1, 0,                                    /* cinit. */
        1, 2, 1, Document, 4, 1, 0,             /* Script and its class trait. */
        3
    };
    emit(abc, declarations);
    const Bytes code = constructor();
    body(abc, 0, 9, 6, 2, 3, &code[0], code.size());
    const unsigned char statics[] = {0x47};
    body(abc, 1, 0, 1, 2, 2, statics, sizeof(statics));
    const unsigned char activate[] = {
        0xd0, 0x30, 0xd0, 0x60, MovieClip, 0x30, 0x60, MovieClip, 0x58, 0, 0x1d, 0x68, Document, 0x47
    };
    body(abc, 2, 2, 1, 0, 2, activate, sizeof(activate));
    return abc;
}


/* EN: Build one SWF 9 frame with the generated document ABC and root binding.
 * RU: Собрать кадр SWF 9 с ABC класса документа и привязкой корня. */
Bytes image()
{
    const unsigned char header[] = {'F', 'W', 'S', 9, 0, 0, 0, 0, 8, 0, 0, 12, 1, 0};
    Bytes swf(header, header + sizeof(header));
    const unsigned char attrs[] = {8, 0, 0, 0};
    tag(swf, 69, attrs, sizeof(attrs));
    const Bytes abc = block();
    tag(swf, 82, &abc[0], abc.size());
    const unsigned char symbol[] = {1, 0, 0, 0, 'B', 'u', 't', 't', 'o', 'n', 'T', 'e', 's', 't', 0};
    tag(swf, 76, symbol, sizeof(symbol));
    tag(swf, 1);
    tag(swf, 0);
    for (unsigned int i = 0; i < 4; ++i)
    {
        swf[4 + i] = static_cast<unsigned char>(swf.size() >> (i * 8));
    }
    return swf;
}


/* EN: Inspect a visible state pixel and ensure the separate hit geometry stays unpainted.
 * RU: Проверить пиксель видимого состояния и отсутствие графики попадания на экране. */
bool rendered(FVM_Context *context, FVM_Object *root, unsigned int color)
{
    const unsigned int width = 32, height = 12;
    unsigned char rgba[4 * width * height] = {0};
    FVM_RasterSurface surface = {rgba, width, height, 4 * width};
    const FVM_Result result = fvm_movieclip_render(context, root, &surface);
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    if (result == FVM_UNSUPPORTED)
    {
        return true;
    }
#endif
    const unsigned char *painted = rgba + (4 * width + 5) * 4;
    const unsigned char *hit = rgba + (4 * width + 15) * 4;
    return result == FVM_OK && painted[color] == 255 && painted[3] == 255 && hit[3] == 0 &&
        painted[(color + 1) % 3] == 0 && painted[(color + 2) % 3] == 0;
}


/* EN: Replace visible art immediately and clear hit detection on the same live button.
 * RU: Заменить видимую графику сразу и отключить попадание у той же кнопки. */
bool replace_live(FVM_Context *context, FVM_Object *root)
{
    using namespace fvm_movieclip_storage;
    FVM_Object *children = 0;
    if (fvm_movieclip_scene_children(root, &children) != FVM_OK || children->indexed.size() != 1)
    {
        return false;
    }
    FVM_Object &button = *children->indexed.begin()->second.object;
    FVM_Value up, over, found;
    if (fvm_avm2::read_button_state(button, FVM_BUTTON_UP_FRAME, up) != FVM_OK ||
        fvm_avm2::read_button_state(button, FVM_BUTTON_OVER_FRAME, over) != FVM_OK)
    {
        return false;
    }
    return fvm_avm2::write_button_state(button, FVM_BUTTON_UP_FRAME, over) == FVM_OK &&
        fvm_avm2::read_button_state(button, FVM_BUTTON_UP_FRAME, found) == FVM_OK &&
        found.object == over.object && parent(up.object) == 0 && parent(over.object) == &button &&
        rendered(context, root, 1) &&
        fvm_avm2::write_button_state(button, FVM_BUTTON_HIT_FRAME, object(0)) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 15, 4) == FVM_OK &&
        rendered(context, root, 1);
}


/* EN: Exercise both engines, moving and clicking independently of the visible geometry.
 * RU: Проверить оба режима, перемещаясь и нажимая независимо от видимой геометрии. */
bool verify(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &swf)
{
    FVM_Context *context = 0;
    if (fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    FVM_Result result = fvm_execution_set_mode(context, mode, 0);
    if (result == FVM_OK)
    {
        result = first_frame(swf, output, context);
    }
    const bool native = mode == FVM_EXECUTION_JIT && fvm_jit_available();
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool passed = result == FVM_OK && output.lines.size() == 1 &&
        output.lines[0] == "true true true true true true true" &&
        rendered(context, output.root, 0) &&
        fvm_gc_collect(context, 0) == FVM_OK &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 5, 4) == FVM_OK &&
        rendered(context, output.root, 0) &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 15, 4) == FVM_OK &&
        rendered(context, output.root, 1) &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_DOWN, 15, 4) == FVM_OK &&
        rendered(context, output.root, 2) &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_UP, 15, 4) == FVM_OK &&
        rendered(context, output.root, 1) &&
        fvm_input_dispatch_mouse(context, FVM_MOUSE_EVENT_MOVE, 25, 4) == FVM_OK &&
        rendered(context, output.root, 0) && replace_live(context, output.root) &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? stats.native_entries >= 3 && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries >= 3);
    std::printf("AS3 SimpleButton states mode %d on %s: %s (%d)\n", mode, fvm_jit_backend_name(),
        passed ? "PASS" : "FAIL", result);
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Run the in-memory SWF with interpreter and native code.
 * RU: Запустить SWF из памяти в интерпретаторе и машинном коде. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return EXIT_FAILURE;
    }
    const Bytes swf = image();
    const bool passed = verify(runtime, FVM_EXECUTION_INTERPRETER, swf) &&
        verify(runtime, FVM_EXECUTION_JIT, swf);
    fvm_runtime_destroy(runtime);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
