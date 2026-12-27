/* Copyright (c) 2026 bhgv
 * [GC:] EN: Verify the shared C90 START tab grid and transactional outputs.
 * RU: Проверить общую START-сетку C90 и транзакционные выходы.
 */
#ifndef FVM_TEST_AVM2_FTE_TAB_CHECKS_HPP
#define FVM_TEST_AVM2_FTE_TAB_CHECKS_HPP
#include "../src/avm2/fte_atoms.h"
#include "../src/capi/text_layout_tab_grid.hpp"
#include "../src/avm2/fte_tab_origin.hpp"
#include <cstdio>

namespace avm2_fte_line_test
{


/* EN: Confirm explicit stops, arithmetic continuation and old finite semantics.
 * RU: Проверить явные позиции, арифметическое продолжение и прежнюю конечную сетку. */
inline bool tab_grid_arithmetic()
{
    const double stops[] = {20, 50};
    double x = -1;
    return fvm_text_next_tab(12, stops, 2, 36, x) && x == 20 &&
        fvm_text_next_tab(32, stops, 2, 36, x) && x == 50 &&
        fvm_text_next_tab(62, stops, 2, 36, x) && x == 86 &&
        fvm_text_next_tab(86, stops, 2, 36, x) && x == 122 &&
        fvm_text_next_tab(-10, 0, 0, 36, x) && x == 36 &&
        !fvm_text_next_tab(100, stops, 2, 0, x) && x == 36 &&
        !fvm_text_next_tab(1000000, stops, 2, 36, x) && x == 36;
}


/* EN: Check both offset directions, exhausted explicit grid and exact origin.
 * RU: Проверить оба знака смещения, исчерпание явной сетки и точное начало. */
inline bool tab_origin_arithmetic()
{
    const double stops[] = {20, 50};
    double local[64];
    size_t count = 0;
    using fvm_avm2::fte_local_tab_grid;
    return fte_local_tab_grid(stops, 2, 6, 36, local, count) == FVM_OK &&
        count == 2 && local[0] == 14 && local[1] == 44 &&
        fte_local_tab_grid(stops, 2, -6, 36, local, count) == FVM_OK &&
        count == 2 && local[0] == 26 && local[1] == 56 &&
        fte_local_tab_grid(stops, 2, 50, 36, local, count) == FVM_OK &&
        count == 1 && local[0] == 36 &&
        fte_local_tab_grid(stops, 2, 62, 36, local, count) == FVM_OK &&
        count == 1 && local[0] == 24 &&
        fte_local_tab_grid(0, 0, 6, 36, local, count) == FVM_OK &&
        count == 1 && local[0] == 30 &&
        fte_local_tab_grid(0, 0, -6, 36, local, count) == FVM_OK &&
        count == 1 && local[0] == 42;
}


/* [GC:] EN: Rooted source from the real AS movie: second hard line is B-tab-A.
 * Use sorted positions, check a real synthetic tab atom; reject duplicate
 * positions without altering an existing result. Release detached ownership.
 * RU: Удерживаемый источник реального AS-ролика: вторая строка Б-tab-A.
 * Использовать сортированные позиции, проверить настоящий атом табуляции,
 * отклонить дубликаты без изменения существующего выхода. Освободить снимок. */
inline bool custom_tabs(FVM_Context *context, FVM_AVM2Movie *movie, FVM_Object *source)
{
    const double stops[] = {20, 50};
    const double duplicate[] = {20, 20};
    FVM_FTELineLayout line = FVM_FTELineLayout();
    FVM_FTEAtomTable *table = 0;
    FVM_FTEAtom atom;
    const bool success = tab_grid_arithmetic() &&
        fvm_fte_compose_line_start_tabs(context, movie, source, 5, 100, 0, stops, 2, &line, &table) == FVM_OK &&
        line.length == 3 && line.advance == 32 && line.has_tabs &&
        fvm_fte_atom_table_count(table) == 3 &&
        fvm_fte_atom_table_get(table, 1, &atom) == FVM_OK && atom.begin == 6 &&
        atom.x == 12 && atom.width == 8;
    FVM_Path *path = line.path;
    FVM_FTEAtomTable *prior = table;
    const bool rejected =
        fvm_fte_compose_line_start_tabs(context, movie, source, 5, 100, 0, duplicate, 2, &line, &table) ==
            FVM_INVALID_ARGUMENT && line.path == path && table == prior;
    fvm_fte_line_layout_dispose(&line);
    fvm_fte_atom_table_destroy(table);
    table = 0;
    const bool offset = tab_origin_arithmetic() &&
        fvm_fte_compose_line_tab_offset(context, movie, source, 5, 100, 0, stops, 2, 6,
            &line, &table) == FVM_OK && line.advance == 26 &&
        fvm_fte_atom_table_get(table, 1, &atom) == FVM_OK && atom.x == 12 && atom.width == 2;
    fvm_fte_line_layout_dispose(&line);
    fvm_fte_atom_table_destroy(table);
    if (!success || !rejected || !offset)
    {
        std::fprintf(stderr, "FTE START tab C API failed\n");
    }
    return success && rejected && offset;
}


/* [GC:] EN: Compose the rooted second line B-tab-A with aligned descriptors.
 * Verify positive offset, atom geometry, discarded explicit anchor and
 * malformed UTF-8 preserving both existing output handles.
 * RU: Скомпоновать вторую удерживаемую строку Б-tab-A с привязками.
 * Проверить положительное смещение, атомы, отброшенную позицию и
 * неверный UTF-8 с сохранением обоих существующих выходов. */
inline bool aligned_tabs(FVM_Context *context, FVM_AVM2Movie *movie, FVM_Object *source)
{
    const double stops[] = {20, 50};
    const FVM_TextTabAlignment alignments[] = {
        {FVM_TEXT_TAB_CENTER, 0, 0}, {FVM_TEXT_TAB_END, 0, 0}
    };
    FVM_FTELineLayout line = FVM_FTELineLayout();
    FVM_FTEAtomTable *table = 0;
    FVM_FTEAtom tab, letter;
    const bool first = fvm_fte_compose_line_aligned_tabs(context, movie, source,
        5, 100, 0, stops, alignments, 2, 0, &line, &table) == FVM_OK &&
        line.advance == 26 && line.has_tabs && line.length == 3 &&
        fvm_fte_atom_table_get(table, 1, &tab) == FVM_OK && tab.x == 12 && tab.width == 2 &&
        fvm_fte_atom_table_get(table, 2, &letter) == FVM_OK && letter.x == 14;
    const FVM_TextTabAlignment invalid[] = {{FVM_TEXT_TAB_DECIMAL, "\xc0\x80", 2}};
    FVM_Path *path = line.path;
    FVM_FTEAtomTable *prior = table;
    const bool rejected = fvm_fte_compose_line_aligned_tabs(context, movie, source,
        5, 100, 0, stops, invalid, 1, 0, &line, &table) == FVM_INVALID_ARGUMENT &&
        line.path == path && table == prior && line.advance == 26;
    fvm_fte_line_layout_dispose(&line);
    fvm_fte_atom_table_destroy(table);
    table = 0;
    const bool shifted = fvm_fte_compose_line_aligned_tabs(context, movie, source,
        5, 100, 0, stops, alignments, 2, 6, &line, &table) == FVM_OK &&
        line.advance == 44 && fvm_fte_atom_table_get(table, 2, &letter) == FVM_OK && letter.x == 32;
    fvm_fte_line_layout_dispose(&line);
    fvm_fte_atom_table_destroy(table);
    table = 0;
    const bool discarded = fvm_fte_compose_line_aligned_tabs(context, movie, source,
        5, 100, 0, stops, alignments, 2, 20, &line, &table) == FVM_OK &&
        line.advance == 30 && fvm_fte_atom_table_get(table, 2, &letter) == FVM_OK && letter.x == 18;
    fvm_fte_line_layout_dispose(&line);
    fvm_fte_atom_table_destroy(table);
    if (!first || !rejected || !shifted || !discarded)
    {
        std::fprintf(stderr, "FTE aligned tab C API failed\n");
    }
    return first && rejected && shifted && discarded;
}

}
#endif
