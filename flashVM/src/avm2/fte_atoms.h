/* Copyright (c) 2026 bhgv
 * [GC:] EN: Detached and scene-backed FTE logical atom queries.
 * RU: Независимые и связанные со сценой запросы логических атомов FTE.
 */
#ifndef FVM_AVM2_FTE_ATOMS_H
#define FVM_AVM2_FTE_ATOMS_H
#include "fte_line_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Packed logical atom, all indices in block UTF-16 and geometry in line-local pixels.
 * RU: Логический атом: индексы UTF-16 блока, геометрия в локальных пикселях строки. */
typedef struct FVM_FTEAtom
{
    size_t begin;       /* Inclusive index / Включительное начало. */
    size_t end;         /* Exclusive index / Исключительный конец. */
    double x;           /* Logical left edge / Логический левый край. */
    double y;           /* Top relative to baseline / Верх относительно базовой линии. */
    double width;       /* Cluster pen advance / Продвижение кластера. */
    double height;      /* Line metric height / Высота метрик строки. */
    int word_boundary;  /* Unicode boundary at begin / Граница Unicode в начале. */
} FVM_FTEAtom;

typedef struct FVM_FTEAtomTable FVM_FTEAtomTable; /* Detached immutable table / Независимая таблица. */

/* [GC:] EN: Same contract as compose_line; additionally transfer an owned atom
 * table on SUCCESS (even if empty). Dispose line layout and atom table independently.
 * COMPLETE/INSUFFICIENT_WIDTH return null table; both outputs unchanged on error.
 * RU: Контракт compose_line; при SUCCESS также передать собственную таблицу атомов
 * (даже пустую). Раскладку строки и таблицу освобождать отдельно. COMPLETE/INSUFFICIENT_WIDTH
 * возвращают null; при ошибке оба выхода неизменны. */
FVM_Result fvm_fte_compose_line_atoms(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, FVM_FTELineLayout *out,
    FVM_FTEAtomTable **atoms);

/* EN: Read immutable table count/index or release the owned table (null allowed).
 * No context required, immutable readers may run concurrently.
 * RU: Прочитать размер/индекс неизменяемой таблицы или освободить её (null допустим).
 * Контекст не нужен, параллельное чтение допустимо. */
size_t fvm_fte_atom_table_count(const FVM_FTEAtomTable *table);
FVM_Result fvm_fte_atom_table_get(const FVM_FTEAtomTable *table, size_t index, FVM_FTEAtom *out);
void fvm_fte_atom_table_destroy(FVM_FTEAtomTable *table);

/* [GC:] EN: Borrow an owner-thread rooted line; query its immutable snapshot.
 * STATIC returns UNSUPPORTED; bad handles/indices INVALID_ARGUMENT. Char and
 * point lookup publish -1 on miss. Point uses Stage pixels, not device pixels.
 * Outputs unchanged on failure. No guest callbacks.
 * RU: Заимствовать удерживаемую строку в потоке владельца; запросить снимок.
 * STATIC — UNSUPPORTED; неверные дескрипторы/индексы — INVALID_ARGUMENT.
 * Поиск символа/точки выдаёт -1 при промахе. Точка в пикселях сцены, не устройства.
 * При ошибке выходы неизменны. Без гостевых вызовов. */
FVM_Result fvm_fte_line_atom_count(FVM_Context *context, FVM_Object *line, size_t *out);
FVM_Result fvm_fte_line_atom(FVM_Context *context, FVM_Object *line, size_t index, FVM_FTEAtom *out);
FVM_Result fvm_fte_line_atom_at_char(FVM_Context *context, FVM_Object *line, long index, long *out);
FVM_Result fvm_fte_line_atom_at_point(FVM_Context *context, FVM_Object *line, double stage_x,
    double stage_y, long *out);

#ifdef __cplusplus
}
#endif
#endif
