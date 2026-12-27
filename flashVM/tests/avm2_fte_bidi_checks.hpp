/* Copyright (c) 2026 bhgv
 * [GC:] EN: Native detached/scene checks of actual SWF bidirectional snapshots.
 * RU: Нативные проверки независимых/сценических снимков bidi настоящего SWF.
 */
#ifndef FVM_TEST_AVM2_FTE_BIDI_CHECKS_HPP
#define FVM_TEST_AVM2_FTE_BIDI_CHECKS_HPP
#include "avm2_fte_line_checks.hpp"

namespace avm2_fte_bidi_test
{
/* EN: Identify the dedicated document through its declared managed field.
 * RU: Определить отдельный документ по объявленному управляемому полю. */
inline bool is_document(FVM_Object *root)
{
    FVM_Value value;
    return root && fvm_avm2::debug_declared_field(*root, "bidiSource",
        sizeof("bidiSource") - 1, value) == FVM_OK && value.type == FVM_VALUE_OBJECT;
}


/* [GC:] EN: Check both rooted lines after GC and the independent C ABI;
 * failures must keep an existing snapshot and caller-owned output unchanged.
 * RU: Проверить обе удерживаемые строки после GC и независимый C ABI;
 * при отказах прежний снимок и выход вызывающего неизменны. */
inline bool run(FVM_Context *context, FVM_Object *root)
{
    using namespace avm2_fte_line_test;
    FVM_ObjectRootScope retained(context, root);
    FVM_Value source, rtl, mixed;
    if (fvm_gc_collect(context, 0) != FVM_OK ||
        fvm_avm2::debug_declared_field(*root, "bidiSource", sizeof("bidiSource") - 1, source) != FVM_OK ||
        fvm_avm2::debug_declared_field(*root, "bidiScene", sizeof("bidiScene") - 1, rtl) != FVM_OK ||
        fvm_avm2::debug_declared_field(*root, "mixedLine", sizeof("mixedLine") - 1, mixed) != FVM_OK ||
        source.type != FVM_VALUE_OBJECT || rtl.type != FVM_VALUE_OBJECT || mixed.type != FVM_VALUE_OBJECT)
    {
        return false;
    }
    FVM_AVM2Movie *movie = fvm_avm2_domain_plan(fvm_avm2_bound_domain(root->resource_result.object));
    FVM_FTEAtom atom;
    long hit = -1;
    size_t count = 0;
    if (!movie || fvm_fte_line_atom_count(context, mixed.object, &count) != FVM_OK || count != 4 ||
        fvm_fte_line_atom(context, mixed.object, 1, &atom) != FVM_OK ||
        atom.begin != 1 || atom.end != 2 || atom.bidi_level != 1 || !near(atom.x, 24) ||
        fvm_fte_line_atom(context, rtl.object, 0, &atom) != FVM_OK ||
        atom.begin || atom.end != 1 || atom.bidi_level != 1 || !near(atom.x, 12) ||
        fvm_fte_line_atom_at_point(context, rtl.object, 16, 70, &hit) != FVM_OK || hit != 1 ||
        fvm_fte_line_atom_at_char(context, rtl.object, 0, &hit) != FVM_OK || hit != 0)
    {
        return false;
    }

    AtomSnapshot snapshot;
    if (fvm_fte_compose_line_bidi(context, movie, source.object, 0, 100, 0, 1,
            &snapshot.line.value, &snapshot.atoms) != FVM_OK ||
        snapshot.line.value.outcome != FVM_FTE_LINE_SUCCESS || !near(snapshot.line.value.advance, 24) ||
        fvm_fte_atom_table_count(snapshot.atoms) != 2 ||
        fvm_fte_atom_table_get(snapshot.atoms, 1, &atom) != FVM_OK || atom.bidi_level != 1 ||
        atom.begin != 1 || atom.end != 2 || !near(atom.x, 0) || !near(atom.width, 12) || !atom.word_boundary)
    {
        return false;
    }

    // EN: A fresh width for each line, while retaining paragraph context.
    // RU: Новая ширина каждой строки с сохранением контекста абзаца.
    AtomSnapshot first, second;
    if (fvm_fte_compose_line_bidi(context, movie, source.object, 0, 12, 0, 1,
            &first.line.value, &first.atoms) != FVM_OK || first.line.value.length != 1 ||
        fvm_fte_compose_line_bidi(context, movie, source.object, 1, 100, 0, 1,
            &second.line.value, &second.atoms) != FVM_OK || second.line.value.begin != 1 ||
        second.line.value.length != 1 || fvm_fte_atom_table_get(second.atoms, 0, &atom) != FVM_OK ||
        atom.begin != 1 || atom.end != 2 || atom.bidi_level != 1 || !near(atom.x, 0))
    {
        return false;
    }

    Line refused;
    refused.value.begin = 999;
    FVM_FTEAtomTable *unchanged = snapshot.atoms;
    if (fvm_fte_compose_line_bidi(context, movie, source.object, 3, 100, 0, 1,
            &refused.value, &unchanged) != FVM_INVALID_ARGUMENT ||
        fvm_fte_compose_line_bidi(context, movie, source.object, 0, 100, 0, 2,
            &refused.value, &unchanged) != FVM_INVALID_ARGUMENT ||
        unchanged != snapshot.atoms || refused.value.begin != 999 || refused.value.path)
    {
        return false;
    }

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
    // EN: Original box at visual left, triangle at visual right; check ink,
    // not only metadata. The test font maps two Hebrew scalars to these shapes.
    // RU: Исходный прямоугольник слева, треугольник справа; проверять контур,
    // не только метаданные. Тестовый шрифт сопоставляет два RTL-скаляра фигурам.
    FVM_Path *path = 0;
    if (fvm_path_create(&path) != FVM_OK)
    {
        return false;
    }
    const FVM_Affine move = {1, 0, 0, 1, 0, 16};
    unsigned char pixels[32 * 24 * 4] = {0};
    FVM_RasterSurface surface = {pixels, 32, 24, 32 * 4};
    const FVM_RasterColor color = {255, 255, 255, 255};
    const bool ink_ok = fvm_path_append(path, snapshot.line.value.path, &move) == FVM_OK &&
        fvm_path_draw(path, &surface, color, 0, 0) == FVM_OK &&
        pixels[(9 * 32 + 1) * 4 + 3] == 255 &&
        pixels[(9 * 32 + 13) * 4 + 3] == 0 &&
        pixels[(9 * 32 + 17) * 4 + 3] == 255;
    fvm_path_destroy(path);
    if (!ink_ok)
    {
        return false;
    }
#endif
    fvm_fte_line_layout_dispose(&snapshot.line.value);
    return fvm_fte_atom_table_get(snapshot.atoms, 1, &atom) == FVM_OK && atom.bidi_level == 1;
}
}
#endif
