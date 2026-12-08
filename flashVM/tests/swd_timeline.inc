/* Copyright (c) 2026 bhgv
 * EN: Check exact source locations on loaded and independently imported timelines.
 * RU: Проверить точные позиции на загруженных и отдельно импортированных шкалах.
 */
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"


/* EN: Track source breakpoint and step hits in the chosen engine.
 * RU: Учитывать остановки по точке и шагу в выбранном движке. */
struct TimelineProbe
{
    unsigned stops;         /* Number of stops in the second source file. */
    FVM_CrashEngine engine; /* Required engine at both stops. */
};


/* EN: End the test with the failed stage name. RU: Завершить тест с именем этапа. */
static void check_timeline(bool passed, const char *stage)
{
    if (!passed)
    {
        fprintf(stderr, "SWD timeline: %s\n", stage);
        exit(EXIT_FAILURE);
    }
}


/* EN: Verify both stops belong to Second.as and step after its breakpoint.
 * RU: Проверить остановки в Second.as и после точки выполнить шаг. */
static FVM_Result timeline_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *userdata)
{
    TimelineProbe &probe = *static_cast<TimelineProbe *>(userdata);
    FVM_DebugFrame frame;
    check_timeline(fvm_debug_frame_at(context, 0, &frame) == FVM_OK && frame.engine == probe.engine,
                   "unexpected execution engine");
    ++probe.stops;
    check_timeline(point->line == probe.stops && point->source && !std::strcmp(point->source, "Second.as"),
                   "breakpoint or step stopped outside Second.as");
    return probe.stops == 1 ? fvm_debug_step_source(context, 0) : FVM_OK;
}


/* EN: Append one two-line action block and its complete frame. Map the block
 * to the indicated unit. Both calls write the same bytes to different offsets.
 * RU: Добавить двухстрочный блок действий, кадр и карту указанного модуля.
 * Оба вызова пишут одинаковый байткод по разным смещениям. */
static void timeline_frame(Bytes &swf, Bytes &swd, unsigned unit, const char *path)
{
    const unsigned char code[] = {0x96, 2, 0, 5, 1, 0x17, 0x96, 2, 0, 5, 0, 0x17, 0};
    swf.number((12 << 6) | sizeof(code), 2);
    const size_t start = swf.data.size();
    for (size_t i = 0; i < sizeof(code); ++i)
    {
        swf.byte(code[i]);
    }
    swf.number(1 << 6, 2);
    swd.number(0);
    swd.number(unit);
    swd.number(0);
    swd.text(path);
    swd.text("true;\nfalse;\n");
    for (unsigned line = 1; line <= 2; ++line)
    {
        swd.number(1);
        swd.number(unit);
        swd.number(line);
        swd.number((unsigned long)(start + (line - 1) * 6));
    }
}


/* EN: Embed the same pair of source-mapped frames on the root or in a sprite.
 * RU: Поместить те же два кадра с картой исходников в корень или в спрайт. */
static void timeline_movie(Bytes &swf, Bytes &swd, bool sprite)
{
    const size_t start = movie(swf);
    swf.data.resize(start - 2);
    swf.data[12] = sprite ? 1 : 2;
    symbols(swd, start);
    swd.data.resize(24);
    const size_t sprite_header = swf.data.size();
    if (sprite)
    {
        swf.number((39 << 6) | 63, 2);
        swf.number(0);
        swf.number(1, 2);
        swf.number(2, 2);
    }
    timeline_frame(swf, swd, 7, "First.as");
    timeline_frame(swf, swd, 8, "Second.as");
    if (sprite)
    {
        swf.number(0, 2);
        const size_t length = swf.data.size() - sprite_header - 6;
        for (unsigned i = 0; i < 4; ++i)
        {
            swf.data[sprite_header + 2 + i] = (unsigned char)(length >> (8 * i));
        }
        swf.number((26 << 6) | 6, 2);
        swf.byte(6);
        swf.number(1, 2);
        swf.number(1, 2);
        swf.byte(0);
        swf.number(1 << 6, 2);
    }
    swf.number(0, 2);
    swd.number(0xffffffffUL);
    for (unsigned i = 0; i < 4; ++i)
    {
        swf.data[4 + i] = (unsigned char)(swf.data.size() >> (8 * i));
    }
}


/* EN: Import before attaching SWD. Verify playback and direct action execution
 * distinguish the repeated blocks even when JIT shares their compiled code.
 * RU: Импортировать до установки SWD. Убедиться, что проигрывание и прямой
 * запуск различают блоки, даже если JIT повторно использует сгенерированный код. */
static void timeline_sources(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    Bytes swf, swd;
    timeline_movie(swf, swd, false);
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    check_timeline(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
                   fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
                   fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
                   fvm_load_memory(context, swf.data.begin(), swf.data.size()) == FVM_OK &&
                   fvm_swf_root(context, &root) == FVM_OK, "import two frames");
    check_timeline(fvm_debug_load_swd(context, swf.data.begin(), swf.data.size(), swd.data.begin(), swd.data.size()) ==
                   FVM_OK, "attach SWD after import");
    TimelineProbe probe = {0, mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        FVM_CRASH_ENGINE_JIT : FVM_CRASH_ENGINE_INTERPRETER};
    check_timeline(fvm_debug_set_breakpoint_handler(context, timeline_stop, &probe) == FVM_OK &&
                   fvm_debug_set_source_breakpoint(context, 8, 1, 1) == FVM_OK, "set point in the second frame");
    check_timeline(fvm_movieclip_advance(context, root, 1) == FVM_OK && !probe.stops,
                   "the first frame must run through");
    check_timeline(fvm_movieclip_advance(context, root, 1) == FVM_OK && probe.stops == 2,
                   "the second frame must stop on its point and step");
    probe.stops = 0;
    check_timeline(fvm_swf_execute_actions(context) == FVM_OK && probe.stops == 2,
                   "direct SWF action execution must keep its exact offset");
    fvm_context_destroy(context);
}


/* [GC:] EN: Load an independent movie and pin it until its caller finishes.
 * RU: Загрузить отдельный фильм и удерживать его до завершения проверки. */
static FVM_Object *pin_import(FVM_Context *context, const Bytes &swf)
{
    FVM_Object *root = 0;
    check_timeline(fvm_movieclip_load_swf(context, swf.data.begin(), swf.data.size(), "_root", &root) == FVM_OK &&
                   fvm_gc_pin(context, root) == FVM_OK, "import an independent SWF");
    return root;
}


/* EN: Attach SWD after import. A same-DebugID build and a shared JIT body must
 * not confuse the two files. After collection, an import can bind to live SWD.
 * RU: Установить SWD после импорта. Совпадающий DebugID и общий JIT-код не
 * должны смешивать файлы. После сборки мусора новый импорт связывается с SWD. */
static void imported_timeline_sources(FVM_Runtime *runtime, FVM_ExecutionMode mode, bool sprite)
{
    Bytes swf, swd;
    timeline_movie(swf, swd, sprite);
    Bytes other;
    other.data = swf.data;
    ++other.data[11]; /* Distinct frame rate, with the same DebugID, actions and byte length. */
    FVM_Context *context = 0;
    check_timeline(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
                   fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK &&
                   fvm_execution_set_mode(context, mode, 0) == FVM_OK, "prepare context for separate imports");
    FVM_Object *foreign = pin_import(context, other);
    FVM_Object *original = pin_import(context, swf);
    FVM_Object *duplicate = pin_import(context, swf);
    check_timeline(context->crash.imports.size() == 2, "share exact imports without merging same-DebugID builds");
    check_timeline(fvm_debug_load_swd(context, swf.data.begin(), swf.data.size(), swd.data.begin(), swd.data.size()) ==
                   FVM_OK, "attach SWD after independent import");
    TimelineProbe probe = {0, mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        FVM_CRASH_ENGINE_JIT : FVM_CRASH_ENGINE_INTERPRETER};
    check_timeline(fvm_debug_set_breakpoint_handler(context, timeline_stop, &probe) == FVM_OK &&
                   fvm_debug_set_source_breakpoint(context, 8, 1, 1) == FVM_OK, "set point in the imported frame");
    check_timeline(fvm_movieclip_advance(context, foreign, 2) == FVM_OK && !probe.stops,
                   "same DebugID must not bind a different build");
    check_timeline(fvm_movieclip_advance(context, original, 2) == FVM_OK && probe.stops == 2,
                   "the retained image must bind at late attachment");
    check_timeline(fvm_gc_unpin(context, original) == FVM_OK && fvm_gc_unpin(context, foreign) == FVM_OK &&
                   fvm_gc_collect(context, 0) == FVM_OK && context->crash.imports.size() == 1,
                   "collect the unused image and keep the duplicate's image");
    probe.stops = 0;
    check_timeline(fvm_movieclip_advance(context, duplicate, 2) == FVM_OK && probe.stops == 2,
                   "the duplicate must remain mapped after collection");
    check_timeline(fvm_gc_unpin(context, duplicate) == FVM_OK && fvm_gc_collect(context, 0) == FVM_OK &&
                   context->crash.imports.empty(), "release the final imported image with its actions");
    FVM_Object *reopened = pin_import(context, swf);
    probe.stops = 0;
    check_timeline(fvm_movieclip_advance(context, reopened, 2) == FVM_OK && probe.stops == 2,
                   "the reopened import must bind to already installed SWD");
    fvm_context_destroy(context);
}
