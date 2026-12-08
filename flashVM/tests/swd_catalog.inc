/* Copyright (c) 2026 bhgv
 * EN: Debug two SWF builds with identical scripts in the same context.
 * RU: Отлаживать два SWF с одинаковыми скриптами в одном контексте.
 */
#include "../src/core/source_debug_view.h"


/* EN: Track source identity and step location through a stop.
 * RU: Учитывать исходник и позицию шага при остановке. */
struct CatalogProbe
{
    unsigned long unit;    /* Expected catalog selector. */
    const char *path;       /* Expected debugger label. */
    unsigned long stops;   /* Point on line one and Step on line two. */
    FVM_CrashEngine engine; /* Required engine at both stops. */
};


/* EN: Check both the current source and the breakpoint's public label.
 * RU: Проверить текущий исходник и видимую метку точки останова. */
static FVM_Result catalog_stop(FVM_Context *context, const FVM_DebugBreakpoint *point, void *userdata)
{
    CatalogProbe &probe = *static_cast<CatalogProbe *>(userdata);
    FVM_DebugSourcePosition source;
    FVM_DebugFrame frame;
    ++probe.stops;
    check_timeline(fvm_debug_current_source(context, &source) == FVM_OK && source.module_id == probe.unit &&
                   point->line == probe.stops && !std::strcmp(point->source, probe.path) &&
                   fvm_debug_frame_at(context, 0, &frame) == FVM_OK && frame.engine == probe.engine,
                   "stop and step must use the active image's module and label");
    return probe.stops == 1 ? fvm_debug_step_source(context, 0) : FVM_OK;
}


/* EN: Attach two builds with the same DebugID, raw module numbers and paths.
 * Verify live stops, catalog replacement, failed attachment and clearing.
 * RU: Подключить два SWF с одним DebugID, номерами модулей и путями.
 * Проверить остановки, замену карты, ошибку подключения и очистку. */
static void catalog_sources(FVM_Runtime *runtime, FVM_ExecutionMode mode)
{
    Bytes main_movie, child_movie, swd;
    timeline_movie(main_movie, swd, false);
    child_movie.data = main_movie.data;
    ++child_movie.data[11]; /* Keep actions, paths, offsets and DebugID identical. */
    FVM_Context *context = 0;
    FVM_Object *root = 0;
    check_timeline(fvm_context_create(runtime, &context) == FVM_OK && fvm_standard_install(context) == FVM_OK &&
                   fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
                   fvm_load_memory(context, main_movie.data.begin(), main_movie.data.size()) == FVM_OK &&
                   fvm_swf_root(context, &root) == FVM_OK, "load first movie");
    FVM_Object *loaded = pin_import(context, child_movie);
    check_timeline(fvm_debug_load_swd(context, main_movie.data.begin(), main_movie.data.size(),
                       swd.data.begin(), swd.data.size()) == FVM_OK &&
                   fvm_debug_load_swd(context, child_movie.data.begin(), child_movie.data.size(),
                       swd.data.begin(), swd.data.size()) == FVM_OK, "attach both maps after movie import");
    size_t count = 0;
    check_timeline(fvm_debug_source_count(context, &count) == FVM_OK && count == 4, "list both sets of files");
    unsigned long child_unit = 0;
    const char *name = 0, *text = 0;
    size_t name_size = 0, text_size = 0;
    check_timeline(fvm_debug_source_at(context, 3, &child_unit, &name, &name_size, &text, &text_size) == FVM_OK &&
                   child_unit != 7 && child_unit != 8 && name_size >= 6 && !std::memcmp(name, "/.swd/", 6),
                   "publish a distinct selector and path");
    const fvm_detail::string child_path(name, name_size);
    swd.data[8] ^= 1;
    check_timeline(fvm_debug_load_swd(context, child_movie.data.begin(), child_movie.data.size(),
                       swd.data.begin(), swd.data.size()) == FVM_INVALID_ARGUMENT &&
                   fvm_debug_source_count(context, &count) == FVM_OK && count == 4, "failed attach leaves both maps");
    swd.data[8] ^= 1;

    CatalogProbe probe = {8, "Second.as", 0, mode == FVM_EXECUTION_JIT && fvm_jit_available() ?
        FVM_CRASH_ENGINE_JIT : FVM_CRASH_ENGINE_INTERPRETER};
    check_timeline(fvm_debug_set_breakpoint_handler(context, catalog_stop, &probe) == FVM_OK &&
                   fvm_debug_set_source_breakpoint(context, 8, 1, 1) == FVM_OK &&
                   fvm_debug_set_source_condition(context, child_unit, 1, "1 == 1", 6) == FVM_OK,
                   "set independent points with colliding raw IDs");
    check_timeline(fvm_movieclip_advance(context, root, 2) == FVM_OK && probe.stops == 2, "step in the main movie");
    probe.unit = child_unit;
    probe.path = child_path.c_str();
    probe.stops = 0;
    check_timeline(fvm_movieclip_advance(context, loaded, 2) == FVM_OK && probe.stops == 2, "step in the loaded movie");

    FVM_DebugSourceSet *snapshot = fvm_debug_retain_sources(context);
    FVM_Context *owner = 0;
    unsigned long copied_unit = 0;
    check_timeline(snapshot && fvm_context_create(runtime, &owner) == FVM_OK &&
                   fvm_debug_install_sources(owner, snapshot) == FVM_OK &&
                   fvm_debug_source_at(owner, 3, &copied_unit, &name, &name_size, &text, &text_size) == FVM_OK &&
                   copied_unit == child_unit && !std::strcmp(name, child_path.c_str()), "copy catalog to another owner");
    fvm_debug_release_sources(snapshot);
    fvm_context_destroy(owner);

    check_timeline(fvm_debug_load_swd(context, child_movie.data.begin(), child_movie.data.size(),
                       swd.data.begin(), swd.data.size()) == FVM_OK &&
                   fvm_debug_source_count(context, &count) == FVM_OK && count == 4 &&
                   fvm_debug_source_at(context, 3, &copied_unit, &name, &name_size, &text, &text_size) == FVM_OK &&
                   copied_unit == child_unit && !std::strcmp(name, child_path.c_str()), "replace only the child's map");
    probe.stops = 0;
    check_timeline(fvm_movieclip_advance(context, loaded, 2) == FVM_OK && !probe.stops, "replacement clears the child point");
    probe.unit = 8;
    probe.path = "Second.as";
    check_timeline(fvm_movieclip_advance(context, root, 2) == FVM_OK && probe.stops == 2, "keep the main point");
    check_timeline(fvm_debug_clear_symbols(context) == FVM_OK &&
                   fvm_debug_source_count(context, &count) == FVM_OK && !count, "clear the context catalog");
    fvm_context_destroy(context);
}
