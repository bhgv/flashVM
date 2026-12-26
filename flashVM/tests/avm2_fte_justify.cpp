/* Copyright (c) 2026 bhgv
 * [GC:] EN: Exercise SpaceJustifier in real SWF execution and the shared C ABI.
 * RU: Проверить SpaceJustifier при исполнении SWF и через общий C ABI.
 */
#include "avm2_fixture.hpp"
#include "../src/avm2/fte_atoms.h"
#include "../src/avm2/fte_line_display.hpp"
#include "../src/avm2/debug_values.hpp"
#include "../src/avm2/domain_resource.hpp"
#include "../src/core/object_root_scope.hpp"
#include "flashvm/standard_text.h"
#include "flashvm/execution_mode.h"
#include "flashvm/jit.h"
#include "flashvm/gc.h"
#include "fixtures/font_data.h"
#include <cstdio>
#include <fstream>
#include <iterator>


namespace
{
using namespace avm2_test;


/* EN: Own the detached outline and atom table until the end of each probe.
 * RU: Владеть отдельным контуром и таблицей атомов до завершения проверки. */
struct Snapshot
{
    FVM_FTELineLayout line; /* Owned result / Собственный результат. */
    FVM_FTEAtomTable *atoms; /* Owned table / Собственная таблица. */


    /* EN: Prepare unused storage. RU: Подготовить свободную память. */
    Snapshot() : line(), atoms(0)
    {
    }


    /* EN: Release both outputs. RU: Освободить оба результата. */
    ~Snapshot()
    {
        fvm_fte_line_layout_dispose(&line);
        fvm_fte_atom_table_destroy(atoms);
    }

private:
    Snapshot(const Snapshot &); /* Unique owner / Единственный владелец. */
    Snapshot &operator=(const Snapshot &); /* No copying / Без копирования. */
};


/* [GC:] EN: Check real mixed-size and paint runs retained by the AS root.
 * The detached C result must share the same logical positions and paint order.
 * RU: Проверить настоящие участки размера и краски, удерживаемые корнем AS.
 * Независимый результат C должен иметь те же позиции и порядок краски. */
bool verify_mixed(FVM_Context *context, FVM_AVM2Movie *movie, FVM_Object *root)
{
    FVM_Value source;
    if (fvm_avm2::debug_declared_field(*root, "mixedSource", 11, source) != FVM_OK ||
        source.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    FVM_ObjectRootScope retained(context, source.object);
    Snapshot snapshot;
    FVM_FTEAtom gap, letter;
    FVM_FTEPaint first, second;
    return fvm_fte_compose_line_justified(context, movie, source.object, 0, 90, 0,
        FVM_FTE_JUSTIFY_ALL, &snapshot.line, &snapshot.atoms) == FVM_OK &&
        snapshot.line.advance == 90 && snapshot.line.unjustified_advance == 48 &&
        fvm_fte_atom_table_get(snapshot.atoms, 1, &gap) == FVM_OK && gap.width == 54 &&
        fvm_fte_atom_table_get(snapshot.atoms, 2, &letter) == FVM_OK && letter.x == 78 && letter.width == 12 &&
        fvm_fte_line_paint_count(&snapshot.line) == 2 &&
        fvm_fte_line_paint(&snapshot.line, 0, &first) == FVM_OK && first.color == 0 &&
        fvm_fte_line_paint(&snapshot.line, 1, &second) == FVM_OK && second.color == 0x008800UL;
}


/* [GC:] EN: Compose one owned C snapshot from the real rooted AS source after GC.
 * RU: Скомпоновать собственный C-снимок из реального удерживаемого AS-источника после GC. */
bool verify_native(FVM_Context *context, FVM_Object *root)
{
    FVM_Value source;
    FVM_Value display;
    if (!root || fvm_avm2::debug_declared_field(*root, "source", 6, source) != FVM_OK ||
        source.type != FVM_VALUE_OBJECT ||
        fvm_avm2::debug_declared_field(*root, "sceneLine", 9, display) != FVM_OK ||
        display.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    FVM_ObjectRootScope retained(context, source.object);
    FVM_ObjectRootScope retained_line(context, display.object);
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    if (!movie || fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    Snapshot first;
    Snapshot last;
    FVM_FTEAtom space, glyph, tail;
    if (fvm_fte_compose_line_justified(context, movie, source.object, 0, 90, 0,
            FVM_FTE_JUSTIFY_NONFINAL, &first.line, &first.atoms) != FVM_OK ||
        first.line.outcome != FVM_FTE_LINE_SUCCESS || first.line.advance != 90 ||
        first.line.unjustified_advance != 60 || first.line.length != 4 ||
        fvm_fte_atom_table_count(first.atoms) != 4 ||
        fvm_fte_atom_table_get(first.atoms, 1, &space) != FVM_OK || space.width != 42 ||
        fvm_fte_atom_table_get(first.atoms, 2, &glyph) != FVM_OK || glyph.x != 66 ||
        fvm_fte_atom_table_get(first.atoms, 3, &tail) != FVM_OK || tail.width != 0 ||
        fvm_fte_compose_line_justified(context, movie, source.object, 4, 90, 0,
            FVM_FTE_JUSTIFY_ALL, &last.line, &last.atoms) != FVM_OK ||
        last.line.advance != 90 || last.line.unjustified_advance != 60 ||
        fvm_fte_line_atom(context, display.object, 2, &glyph) != FVM_OK || glyph.x != 66)
    {
        return false;
    }
    FVM_Path *path = first.line.path;
    FVM_FTEAtomTable *table = first.atoms;
    return fvm_fte_compose_line_justified(context, movie, source.object, 0, 90, 0, 99,
        &first.line, &first.atoms) == FVM_INVALID_ARGUMENT &&
        first.line.path == path && first.atoms == table && first.line.advance == 90 &&
        verify_mixed(context, movie, root);
}


/* [GC:] EN: Install the original TTF face, execute the reference movie in mode,
 * compare trace and execution counters, verify C geometry, destroy the context.
 * RU: Установить собственный TTF, исполнить эталонный SWF в mode, сравнить
 * трассу и счётчики исполнения, проверить геометрию C, уничтожить контекст. */
bool run(FVM_Runtime *runtime, FVM_ExecutionMode mode, const Bytes &image,
    const std::vector<std::string> &expected)
{
    FVM_Context *context = 0;
    if (image.empty() || fvm_context_create(runtime, &context) != FVM_OK)
    {
        return false;
    }
    Trace output;
    const bool ready = fvm_standard_text_register_font(context, "FVM Justify", fvm_test_font,
        sizeof(fvm_test_font), 0) == FVM_OK &&
        fvm_execution_set_mode(context, mode, 0) == FVM_OK &&
        fvm_gc_string_mode(context, FVM_GC_STRINGS_TRACED) == FVM_OK;
    const FVM_Result status = ready ? first_frame(image, output, context) : FVM_ERROR;
    FVM_ExecutionStats stats;
    stats.struct_size = sizeof(stats);
    const bool native = mode == FVM_EXECUTION_JIT;
    const bool passed = status == FVM_OK && output.lines == expected &&
        fvm_execution_get_stats(context, &stats) == FVM_OK &&
        (native ? fvm_jit_available() && stats.native_entries && !stats.interpreter_entries && !stats.fallbacks :
            !stats.native_entries && stats.interpreter_entries) &&
        verify_native(context, output.root);
    if (passed)
    {
        std::printf("SpaceJustifier mode %d on %s, %lu native entries\n",
            mode, fvm_jit_backend_name(), stats.native_entries);
    }
    else
    {
        std::fprintf(stderr, "SpaceJustifier mode %d failed with %d\n", mode, status);
        for (size_t i = 0; i < output.lines.size(); ++i)
        {
            std::fprintf(stderr, "%s\n", output.lines[i].c_str());
        }
    }
    fvm_context_destroy(context);
    return passed;
}
}


/* EN: Without arguments test invalid-output handling; with --reference SWF TRACE 1
 * exercise both execution modes on an independent ASC movie.
 * RU: Без аргументов проверить выход при ошибке; с --reference SWF TRACE 1
 * выполнить независимый фильм ASC обоими способами исполнения. */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        FVM_FTELineLayout line = FVM_FTELineLayout();
        line.advance = 88;
        FVM_FTEAtomTable *atoms = 0;
        return fvm_fte_compose_line_justified(0, 0, 0, 0, 90, 0, 99, &line, &atoms) ==
            FVM_INVALID_ARGUMENT && line.advance == 88 && !atoms ? 0 : 1;
    }
    if (argc != 5 || std::strcmp(argv[1], "--reference") || std::strcmp(argv[4], "1"))
    {
        return 1;
    }
    std::ifstream movie_file(argv[2], std::ios::binary);
    std::ifstream trace_file(argv[3]);
    if (!movie_file || !trace_file)
    {
        return 1;
    }
    const std::istreambuf_iterator<char> start(movie_file);
    const Bytes image(start, (std::istreambuf_iterator<char>()));
    std::vector<std::string> expected;
    std::string line;
    while (std::getline(trace_file, line))
    {
        expected.push_back(line);
    }
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    if (fvm_config_init(&config) != FVM_OK || fvm_runtime_create(&config, &runtime) != FVM_OK)
    {
        return 1;
    }
    const bool interpreted = run(runtime, FVM_EXECUTION_INTERPRETER, image, expected);
    const bool compiled = run(runtime, FVM_EXECUTION_JIT, image, expected);
    fvm_runtime_destroy(runtime);
    return interpreted && compiled ? 0 : 1;
}
