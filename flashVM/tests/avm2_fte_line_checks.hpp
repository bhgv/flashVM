/* Copyright (c) 2026 bhgv
 * [GC:] EN: Check line composition from a real interpreter/JIT-created leaf.
 * RU: Проверить компоновку строки из листа, созданного интерпретатором/JIT.
 */
#ifndef FVM_TEST_AVM2_FTE_LINE_CHECKS_HPP
#define FVM_TEST_AVM2_FTE_LINE_CHECKS_HPP
#include "../src/avm2/fte_line_layout.h"
#include "../src/avm2/fte_line_display.hpp"
#include "../src/avm2/fte_atoms.h"
#include "../src/avm2/fte_boundary.h"
#include "../src/avm2/fte_layout_source.h"
#include "../src/avm2/core_members.hpp"
#include "../src/avm2/fte_config.hpp"
#include "../src/avm2/content_storage.hpp"
#include "flashvm/movieclip.h"
#include "../src/avm2/domain_resource.hpp"
#include "../src/avm2/debug_values.hpp"
#include "../src/core/object_root_scope.hpp"
#include "../src/core/value_vector_root_scope.hpp"
#include "../src/avm2/content_group.hpp"
#include "../src/avm2/font_description.hpp"
#include "../src/avm2/element_format.hpp"
#include "../src/avm2/font_lookup.h"
#include "flashvm/gc.h"
#include "avm2_fte_paint_checks.hpp"
#include "avm2_fte_tab_checks.hpp"
#include <cmath>
#include <cstdio>

namespace avm2_fte_line_test
{


/* EN: Keep the path uniquely owned across all failure paths.
 * RU: Сохранять единоличное владение контуром на всех путях отказа. */
struct Line
{
    FVM_FTELineLayout value; /* Detached C value / Независимое значение C. */


    /* EN: Prepare empty output storage. RU: Подготовить пустую выходную память. */
    Line() : value()
    {
    }


    /* EN: Release transferred outlines. RU: Освободить переданные контуры. */
    ~Line()
    {
        fvm_fte_line_layout_dispose(&value);
    }

private:
    Line(const Line &);            /* Unique owner / Единственный владелец. */
    Line &operator=(const Line &); /* No copying / Без копирования. */
};


/* EN: Own independent atoms and outlines across success and failure.
 * RU: Владеть отдельными атомами и контуром при успехе и отказе. */
struct AtomSnapshot
{
    Line line;                /* Existing outline owner / Владелец контура. */
    FVM_FTEAtomTable *atoms;  /* Independent table / Независимая таблица. */


    /* EN: Prepare empty result. RU: Подготовить свободный результат. */
    AtomSnapshot() : atoms(0)
    {
    }


    /* EN: Delete separate table. RU: Освободить независимую таблицу. */
    ~AtomSnapshot()
    {
        fvm_fte_atom_table_destroy(atoms);
    }

private:
    AtomSnapshot(const AtomSnapshot &);            /* Unique owner / Единственный владелец. */
    AtomSnapshot &operator=(const AtomSnapshot &); /* No copying / Без копирования. */
};


/* EN: Compare font-scaled pixels with one 26.6 fixed-point unit of tolerance.
 * RU: Сравнить пиксели с допуском в одну единицу формата 26.6. */
inline bool near(double value, double expected)
{
    return std::fabs(value - expected) <= 1.0 / 64.0;
}


/* EN: Verify independent ink beneath y=0 after the original layout is gone;
 * exact triangle/box interiors demonstrate that contours aren't metric rectangles.
 * RU: Проверить независимые контуры над y=0 после уничтожения раскладки;
 * внутренности треугольника/прямоугольника доказывают, что это не рамки метрик. */
inline bool ink(const FVM_FTELineLayout &line)
{
    FVM_PathBounds bounds;
    int triangle = 0, outside = 0, box = 0;
    return line.path && fvm_path_count(line.path) >= 9 &&
        fvm_path_bounds(line.path, &bounds) == FVM_OK &&
        near(bounds.x_min, 0) && near(bounds.x_max, 22) &&
        near(bounds.y_min, -14) && near(bounds.y_max, 0) &&
        fvm_path_hit_test(line.path, 5, -8, 0, 0, &triangle) == FVM_OK && triangle &&
        fvm_path_hit_test(line.path, 1, -8, 0, 0, &outside) == FVM_OK && !outside &&
        fvm_path_hit_test(line.path, 17, -5, 0, 0, &box) == FVM_OK && box;
}


/* EN: Paint translated independent outlines on the selected raster backend.
 * RU: Нарисовать смещённые независимые контуры выбранным растровым бэкендом. */
inline bool paint(const FVM_FTELineLayout &line)
{
#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    FVM_Path *translated = 0;
    if (fvm_path_create(&translated) != FVM_OK)
    {
        return false;
    }
    const FVM_Affine move = {1, 0, 0, 1, 0, 16};
    unsigned char pixels[32 * 24 * 4] = {0};
    FVM_RasterSurface surface = {pixels, 32, 24, 32 * 4};
    const FVM_RasterColor color = {0x12, 0x34, 0x56, 255};
    const bool ok = fvm_path_append(translated, line.path, &move) == FVM_OK &&
        fvm_path_draw(translated, &surface, color, 0, 0) == FVM_OK &&
        pixels[(8 * 32 + 5) * 4 + 3] == 255 &&
        pixels[(8 * 32 + 0) * 4 + 3] == 0 &&
        pixels[(11 * 32 + 17) * 4 + 3] == 255;
    fvm_path_destroy(translated);
    return ok;
#else
    (void)line;
    return false;
#endif
}


/* [GC:] EN: Exercise initial C ABI with native records even when no AS compiler
 * or font backend is available; create and root valid explicit style slots.
 * RU: Проверить начальный C ABI нативными записями даже без AS-компилятора
 * или шрифтового бэкенда; создать и удержать допустимые поля явного стиля. */
inline bool direct(FVM_Context *context, FVM_AVM2Movie &movie)
{
    using namespace fvm_avm2;
    using namespace fvm_movieclip_storage;
    fvm_detail::vector<FVM_Value> values(3);
    FVM_ValueVectorRootScope roots(context, values);
    if (new_library_value(context, NativeFontDescription, values[0]) != FVM_OK ||
        new_library_value(context, NativeElementFormat, values[1]) != FVM_OK ||
        make_group_node(context, object(0), NativeTextElement, 0, values[2]) != FVM_OK)
    {
        return false;
    }
    const char *names[] = {"fontName", "fontWeight", "fontPosture", "fontLookup", "renderingMode", "cffHinting"};
    const char *defaults[] = {"FVM Device", "bold", "normal", "device", "cff", "horizontalStem"};
    FVM_Value key, value;
    for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        fvm_value_string(&key, names[i]);
        fvm_value_string(&value, defaults[i]);
        if (write_description(*values[0].object, key, value) != FVM_OK)
        {
            return false;
        }
    }
    const char *format_names[] = {"textRotation", "dominantBaseline", "alignmentBaseline", "kerning",
        "locale", "breakOpportunity", "digitCase", "digitWidth", "ligatureLevel", "typographicCase"};
    const char *format_values[] = {"auto", "roman", "useDominantBaseline", "on",
        "en", "auto", "default", "default", "common", "default"};
    for (size_t i = 0; i < sizeof(format_names) / sizeof(*format_names); ++i)
    {
        fvm_value_string(&key, format_names[i]);
        fvm_value_string(&value, format_values[i]);
        if (write_element_format(*values[1].object, key, value) != FVM_OK)
        {
            return false;
        }
    }
    const char *numeric_names[] = {"fontSize", "color", "alpha", "baselineShift", "trackingRight", "trackingLeft"};
    const double numeric_values[] = {20, 0x123456, 0.75, 0, 0, 0};
    for (size_t i = 0; i < sizeof(numeric_names) / sizeof(*numeric_names); ++i)
    {
        fvm_value_string(&key, numeric_names[i]);
        fvm_value_number(&value, numeric_values[i]);
        if (write_element_format(*values[1].object, key, value) != FVM_OK)
        {
            return false;
        }
    }
    fvm_value_string(&key, "fontDescription");
    if (write_element_format(*values[1].object, key, values[0]) != FVM_OK)
    {
        return false;
    }
    lock_element_format(*values[1].object);
    content_store(*values[2].object, Format, values[1]);
    fvm_value_string(&value, "A");
    content_store(*values[2].object, Raw, value);
    AtomSnapshot snapshot;
    FVM_FTELineLayout &line = snapshot.line.value;
    line.begin = 999;
    const FVM_Result status = fvm_fte_compose_line_atoms(context, &movie, values[2].object, 0, 20, 0,
        &line, &snapshot.atoms);
#ifdef FVM_HAS_FONTS
    FVM_FTEAtom atom;
    if (status != FVM_OK || line.outcome != FVM_FTE_LINE_SUCCESS || line.begin ||
        line.length != 1 || !near(line.advance, 12) || !line.path || !fvm_path_count(line.path) ||
        fvm_fte_atom_table_count(snapshot.atoms) != 1 ||
        fvm_fte_atom_table_get(snapshot.atoms, 0, &atom) != FVM_OK ||
        atom.begin || atom.end != 1 || !near(atom.width, 12))
    {
        return false;
    }
    AtomSnapshot narrow, complete, split;
    if (fvm_fte_compose_line_atoms(context, &movie, values[2].object, 0, 5, 0,
            &narrow.line.value, &narrow.atoms) != FVM_OK ||
        narrow.line.value.outcome != FVM_FTE_LINE_INSUFFICIENT_WIDTH ||
        narrow.line.value.path || narrow.atoms ||
        fvm_fte_compose_line_atoms(context, &movie, values[2].object, 1, 20, 0,
            &complete.line.value, &complete.atoms) != FVM_OK ||
        complete.line.value.outcome != FVM_FTE_LINE_COMPLETE || complete.line.value.path || complete.atoms)
    {
        return false;
    }
    // EN: A middle-grapheme scalar boundary must not start an independent atom snapshot.
    // RU: Граница скаляра внутри графемы не должна начинать независимый снимок атомов.
    fvm_value_string(&value, "A\xcc\x81" "A");
    content_store(*values[2].object, Raw, value);
    split.line.value.begin = 999;
    return fvm_fte_compose_line_atoms(context, &movie, values[2].object, 1, 100, 0,
        &split.line.value, &split.atoms) == FVM_INVALID_ARGUMENT &&
        split.line.value.begin == 999 && !split.line.value.path && !split.atoms;
#else
    return status == FVM_UNSUPPORTED && line.begin == 999 && !line.path && !snapshot.atoms;
#endif
}


/* [GC:] EN: Retrieve the rooted public leaf from the actual SWF document,
 * collect, compose both lines, check exact UTF-16 boundaries and ownership.
 * RU: Получить удерживаемый открытый лист настоящего SWF, выполнить GC,
 * скомпоновать обе строки, проверить границы UTF-16 и владение. */
inline bool check(FVM_Context *context, FVM_Object *root)
{
    FVM_Value source;
    if (fvm_avm2::debug_declared_field(*root, "lineSource", sizeof("lineSource") - 1, source) != FVM_OK ||
        source.type != FVM_VALUE_OBJECT)
    {
        std::fprintf(stderr, "FTE managed source missing\n");
        return false;
    }
    FVM_ObjectRootScope retained(context, source.object);
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    if (!movie || fvm_gc_collect(context, 0) != FVM_OK)
    {
        return false;
    }
    // EN: The real SWF placed its first native line on Stage. Its glyph contours
    // and block's traced ownership survive collection, including detached siblings.
    // RU: SWF поместил первую нативную строку на сцену. Контуры глифов и
    // отслеживаемое владение блока сохраняются после GC, включая соседние строки.
    FVM_Object *block = fvm_avm2::content_slot(*source.object, fvm_avm2::Block).object;
    FVM_Object *display = fvm_avm2::load_object(block, fvm_avm2::LibraryFirst + fvm_avm2::BlockFirstLine);
    FVM_Object *next = fvm_avm2::line_load(display, fvm_avm2::LineNext).object;
    if (!block || !display || !next ||
        fvm_avm2::line_load(next, fvm_avm2::LineBlock).object != block ||
        fvm_avm2::line_load(next, fvm_avm2::LinePrev).object != display)
    {
        std::fprintf(stderr, "FTE managed chain missing after GC\n");
        return false;
    }
    // EN: Direct C-entry queries and rejected edits must preserve the real SWF chain.
    // RU: Запросы C-входов и отклонённые правки должны сохранять реальную цепочку SWF.
    FVM_Value found;
    if (fvm_fte_line_at_char(context, block, 2, &found) != FVM_OK || found.object != display ||
        fvm_fte_line_at_char(context, block, 7, &found) != FVM_OK || found.object != next ||
        fvm_fte_line_at_char(context, block, 8, &found) != FVM_INVALID_ARGUMENT || found.object != next ||
        fvm_fte_create_text_line(context, movie, block, next, -1, 0, 0, &found) != FVM_INVALID_ARGUMENT ||
        found.object != next || fvm_fte_release_lines(context, block, next, display) != FVM_INVALID_ARGUMENT ||
        fvm_avm2::line_load(display, fvm_avm2::LineNext).object != next)
    {
        std::fprintf(stderr, "FTE native chain rejection/lookup failed\n");
        return false;
    }
    // EN: Query real atoms from the packed record after traced GC.
    // RU: Запросить реальные атомы из плотной записи после отслеживающего GC.
    FVM_FTEAtom atom;
    size_t count = 999;
    long hit = 999;
    FVM_Value frozen;
    if (fvm_avm2::debug_declared_field(*root, "staticScene", sizeof("staticScene") - 1, frozen) != FVM_OK ||
        frozen.type != FVM_VALUE_OBJECT ||
        fvm_fte_line_atom_count(context, display, &count) != FVM_OK || count != 2 ||
        fvm_fte_line_atom(context, display, 1, &atom) != FVM_OK ||
        atom.begin != 1 || atom.end != 3 || !near(atom.x, 12) || !near(atom.width, 12) ||
        fvm_fte_line_atom(context, display, 2, &atom) != FVM_INVALID_ARGUMENT || atom.begin != 1 ||
        fvm_fte_line_atom_at_char(context, display, 2, &hit) != FVM_OK || hit != 1 ||
        fvm_fte_line_atom_at_char(context, display, 4, &hit) != FVM_OK || hit != -1 ||
        fvm_fte_line_atom_at_point(context, display, 27, 25, &hit) != FVM_OK || hit != 1 ||
        fvm_fte_line_atom_count(context, frozen.object, &count) != FVM_UNSUPPORTED || count != 2 ||
        fvm_avm2::line_load(frozen.object, fvm_avm2::LineAtoms).type != FVM_VALUE_NULL)
    {
        std::fprintf(stderr, "FTE atom table or static GC contract failed\n");
        return false;
    }
    // EN: Shared C navigation reads valid composed lines and leaves the sentinel on error.
    // RU: Общая навигация C читает действительные строки, при отказе сохраняет sentinel.
    long adjacent = 999;
    if (fvm_fte_block_boundary(context, block, 2, FVM_FTE_NEXT_ATOM, &adjacent) != FVM_OK ||
        adjacent != 3 ||
        fvm_fte_block_boundary(context, block, 3, FVM_FTE_NEXT_ATOM, &adjacent) != FVM_OK ||
        adjacent != 5 ||
        fvm_fte_block_boundary(context, block, 9, FVM_FTE_PREVIOUS_WORD, &adjacent) != FVM_INVALID_ARGUMENT ||
        adjacent != 5)
    {
        std::fprintf(stderr, "FTE native boundary query failed\n");
        return false;
    }
    // EN: The C setter must retain custom strings from foreign counted storage.
    // RU: C-setter должен сохранить пользовательскую строку из чужой памяти с длиной.
    char label[] = "native-pending";
    FVM_Value validity;
    fvm_value_string_bytes(&validity, label, sizeof(label) - 1);
    if (fvm_fte_set_line_validity(context, display, &validity) != FVM_OK)
    {
        return false;
    }
    if (fvm_fte_block_boundary(context, block, 2, FVM_FTE_NEXT_ATOM, &adjacent) != FVM_NOT_FOUND ||
        adjacent != 5)
    {
        std::fprintf(stderr, "FTE invalid boundary query changed output\n");
        return false;
    }
    label[0] = 'x';
    if (fvm_gc_collect(context, 0) != FVM_OK ||
        !fvm_avm2::core_name(fvm_avm2::line_load(display, fvm_avm2::LineValidity), "native-pending"))
    {
        std::fprintf(stderr, "FTE custom validity storage failed\n");
        return false;
    }
    fvm_value_string(&validity, "valid");
    if (fvm_fte_set_line_validity(context, display, &validity) != FVM_OK)
    {
        return false;
    }
    // EN: Shape a nested group after GC; a cluster crosses the real leaf boundary.
    // RU: Скомпоновать вложенную группу после GC; кластер пересекает границу листьев.
    FVM_Value group;
    AtomSnapshot grouped;
    if (fvm_avm2::debug_declared_field(*root, "groupSource", sizeof("groupSource") - 1, group) != FVM_OK ||
        group.type != FVM_VALUE_OBJECT ||
        fvm_fte_compose_line_atoms(context, movie, group.object, 0, 100, 0,
            &grouped.line.value, &grouped.atoms) != FVM_OK ||
        grouped.line.value.length != 3 || fvm_fte_atom_table_count(grouped.atoms) != 2 ||
        fvm_fte_atom_table_get(grouped.atoms, 0, &atom) != FVM_OK || atom.begin != 0 || atom.end != 2)
    {
        std::fprintf(stderr, "FTE grouped source snapshot failed\n");
        return false;
    }
    // EN: Read both actual font sizes from the grouped text after GC.
    // RU: Прочитать оба реальных размера шрифта из группы после GC.
    FVM_Value mixed;
    AtomSnapshot faces;
    if (fvm_avm2::debug_declared_field(*root, "mixedSource", sizeof("mixedSource") - 1, mixed) != FVM_OK ||
        mixed.type != FVM_VALUE_OBJECT ||
        fvm_fte_compose_line_atoms(context, movie, mixed.object, 0, 100, 0,
            &faces.line.value, &faces.atoms) != FVM_OK ||
        !near(faces.line.value.advance, 18) || !near(faces.line.value.ascent, 16) ||
        fvm_fte_atom_table_count(faces.atoms) != 2 ||
        fvm_fte_atom_table_get(faces.atoms, 1, &atom) != FVM_OK ||
        atom.begin != 1 || atom.end != 2 || !near(atom.x, 12) || !near(atom.width, 6))
    {
        std::fprintf(stderr, "FTE mixed-face snapshot failed\n");
        return false;
    }
    // EN: Separate detached table and outline lifetimes, plus unchanged failed output.
    // RU: Независимые времена жизни таблицы и контура, неизменный выход при отказе.
    AtomSnapshot snapshot;
    if (fvm_fte_compose_line_atoms(context, movie, source.object, 5, 100, 0,
            &snapshot.line.value, &snapshot.atoms) != FVM_OK ||
        fvm_fte_atom_table_count(snapshot.atoms) != 3 ||
        fvm_fte_atom_table_get(snapshot.atoms, 1, &atom) != FVM_OK ||
        atom.begin != 6 || atom.end != 7 || !near(atom.x, 12) || !near(atom.width, 24))
    {
        std::fprintf(stderr, "FTE detached tab atom failed\n");
        return false;
    }
    Line rejected;
    FVM_FTEAtomTable *untouched = snapshot.atoms;
    rejected.value.begin = 999;
    if (fvm_fte_compose_line_atoms(context, movie, source.object, 2, 100, 0,
            &rejected.value, &untouched) != FVM_INVALID_ARGUMENT ||
        untouched != snapshot.atoms || rejected.value.begin != 999 || rejected.value.path)
    {
        return false;
    }
    fvm_fte_line_layout_dispose(&snapshot.line.value);
    if (fvm_fte_atom_table_get(snapshot.atoms, 1, &atom) != FVM_OK || !near(atom.width, 24))
    {
        return false;
    }
    if (!mixed_paint(context, movie, root) || !custom_tabs(context, movie, source.object) ||
        !aligned_tabs(context, movie, source.object))
    {
        return false;
    }
    unsigned char pixels[64 * 64 * 4] = {0};
    FVM_RasterSurface surface = {pixels, 64, 64, 64 * 4};
    if (fvm_movieclip_render(context, root, &surface) != FVM_OK ||
        pixels[(22 * 64 + 15) * 4 + 3] < 180 ||
        pixels[(22 * 64 + 10) * 4 + 3] != 0 ||
        pixels[(25 * 64 + 27) * 4 + 3] < 180 ||
        pixels[(22 * 64 + 45) * 4 + 3] < 180 || !paint_pixels(pixels, 64 * 4))
    {
        std::fprintf(stderr, "FTE scene pixels failed: %u %u %u\n",
            pixels[(22 * 64 + 15) * 4 + 3], pixels[(22 * 64 + 10) * 4 + 3],
            pixels[(25 * 64 + 27) * 4 + 3]);
        return false;
    }
    Line first, second, too_narrow, forced, completed;
    FVM_Result status = fvm_fte_compose_line(context, movie, source.object, 0, 100, 0, &first.value);
    if (status != FVM_OK || first.value.outcome != FVM_FTE_LINE_SUCCESS ||
        first.value.begin || first.value.length != 5 || first.value.specified_width != 100 ||
        first.value.color != 0x123456UL || first.value.alpha != 0.75 || first.value.has_tabs ||
        !near(first.value.advance, 24) || !near(first.value.ascent, 16) || !near(first.value.descent, 4) ||
        !ink(first.value))
    {
        std::fprintf(stderr, "FTE first line failed: %d, outcome %d, units %lu, width %g, ascent %g, descent %g\n",
            status, first.value.outcome, static_cast<unsigned long>(first.value.length),
            first.value.advance, first.value.ascent, first.value.descent);
        return false;
    }
    status = fvm_fte_compose_line(context, movie, source.object, 5, 100, 0, &second.value);
    if (status != FVM_OK || second.value.outcome != FVM_FTE_LINE_SUCCESS ||
        second.value.begin != 5 || second.value.length != 3 || !second.value.has_tabs ||
        !near(second.value.advance, 48) || !second.value.path || !fvm_path_count(second.value.path))
    {
        std::fprintf(stderr, "FTE second line failed: %d, width %g\n", status, second.value.advance);
        return false;
    }
    if (fvm_fte_compose_line(context, movie, source.object, 0, 5, 0, &too_narrow.value) != FVM_OK ||
        too_narrow.value.outcome != FVM_FTE_LINE_INSUFFICIENT_WIDTH || too_narrow.value.path ||
        fvm_fte_compose_line(context, movie, source.object, 0, 5, 1, &forced.value) != FVM_OK ||
        forced.value.outcome != FVM_FTE_LINE_SUCCESS || forced.value.length != 1 ||
        !near(forced.value.advance, 12) ||
        fvm_fte_compose_line(context, movie, source.object, 8, 100, 0, &completed.value) != FVM_OK ||
        completed.value.outcome != FVM_FTE_LINE_COMPLETE || completed.value.path)
    {
        std::fprintf(stderr, "FTE fit/complete outcomes failed\n");
        return false;
    }
    // EN: Mid-surrogate, mid-CRLF and negative width leave output untouched.
    // RU: Середина суррогатной пары, CRLF и отрицательная ширина сохраняют выход.
    completed.value.begin = 999;
    if (fvm_fte_compose_line(context, movie, source.object, 2, 100, 0, &completed.value) != FVM_INVALID_ARGUMENT ||
        fvm_fte_compose_line(context, movie, source.object, 4, 100, 0, &completed.value) != FVM_INVALID_ARGUMENT ||
        fvm_fte_compose_line(context, movie, source.object, 0, -1, 0, &completed.value) != FVM_INVALID_ARGUMENT ||
        completed.value.begin != 999 || completed.value.path)
    {
        return false;
    }
    // EN: Exhaust native work before font opening; output remains unchanged.
    // RU: Исчерпать работу до открытия шрифта; выход неизменен.
    const unsigned long previous_limit = context->runtime->config.instruction_limit;
    context->runtime->config.instruction_limit = 1;
    status = fvm_fte_compose_line(context, movie, source.object, 0, 100, 0, &completed.value);
    context->runtime->config.instruction_limit = previous_limit;
    return status == FVM_ERROR && completed.value.begin == 999 &&
        fvm_gc_collect(context, 0) == FVM_OK && ink(first.value) && paint(first.value);
}
}
#endif
