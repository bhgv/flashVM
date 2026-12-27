/* Copyright (c) 2026 bhgv
 * [GC:] EN: Detached and scene-backed FTE logical atom queries.
 * RU: Независимые и связанные со сценой запросы логических атомов FTE.
 */
#ifndef FVM_AVM2_FTE_ATOMS_H
#define FVM_AVM2_FTE_ATOMS_H
#include "fte_line_layout.h"
#include "../capi/text_layout_tab_alignment.h"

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
    int word_boundary;  /* Unicode boundary at visual left / Граница Unicode визуально слева. */
    unsigned int bidi_level; /* Resolved embedding level / Уровень bidi. */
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



/* [GC:] EN: Same as compose_line_atoms, with count increasing START positions
 * (px relative to line origin, [0,1000000], max 64). Borrow stops only until
 * return; null with count zero uses the default 36 px grid. After last stop,
 * repeat at 36 px from it. Invalid grid leaves both outputs untouched.
 * RU: Как compose_line_atoms, с count возрастающими позициями START
 * (px от начала строки, [0,1000000], максимум 64). Заимствовать stops до
 * возврата; null при count=0 — обычная сетка 36 px. После последней позиции
 * повторять шаг 36 px от неё. Неверная сетка оставляет оба выхода неизменными. */
FVM_Result fvm_fte_compose_line_start_tabs(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, const double *stops, size_t count,
    FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms);

/* [GC:] EN: Configured START grid with independent lineOffset in px:
 * local pen + offset is the position in the tab grid. Range +/-1000000.
 * A translated stop beyond the supported extent returns UNSUPPORTED.
 * Other arguments and output ownership match compose_line_start_tabs.
 * RU: Настроенная START-сетка с независимым lineOffset в px: локальное
 * перо + offset — позиция в сетке табуляции. Диапазон +/-1000000.
 * Преобразованная позиция за пределом — UNSUPPORTED. Прочие аргументы
 * и владение выходами как у compose_line_start_tabs. */
FVM_Result fvm_fte_compose_line_tab_offset(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, const double *stops, size_t count,
    double offset, FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms);

/* [GC:] EN: Compose like tab_offset, with count parallel alignment records.
 * Null alignments means all START; otherwise borrow count descriptors until
 * return. DECIMAL borrows at most 64 bytes of valid scalar UTF-8 token; an
 * empty or absent token anchors the end. Non-DECIMAL token fields must be
 * empty. No tabs or mandatory separators in tokens. No negative tab advance;
 * skip overlapping stops, with periodic START tail. All inputs are read only.
 * Malformed descriptors -> INVALID_ARGUMENT; ambiguous token cluster or
 * extent/work limits -> UNSUPPORTED. Both outputs unchanged on failure.
 * RU: Как tab_offset, с count параллельными записями привязки.
 * Null alignments — все START; иначе заимствовать count записей до возврата.
 * DECIMAL заимствует до 64 байтов корректного UTF-8; пустой или не найденный
 * токен привязывает конец. У иных типов поля токена должны быть пустыми.
 * Без табуляции или обязательных разделителей в токенах. Без отрицательного
 * продвижения: пропускать перекрывающиеся позиции, хвост START. Входы только
 * для чтения. Неверные записи — INVALID_ARGUMENT; неоднозначный кластер
 * токена, лимит размера или работы — UNSUPPORTED. При ошибке выходы неизменны. */
FVM_Result fvm_fte_compose_line_aligned_tabs(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, const double *stops,
    const FVM_TextTabAlignment *alignments, size_t count, double offset, FVM_FTELineLayout *out,
    FVM_FTEAtomTable **atoms);


/* EN: First horizontal SpaceJustifier modes, with no letter spacing.
 * RU: Первые горизонтальные режимы SpaceJustifier без межбуквенного растяжения. */
typedef enum FVM_FTEJustification
{
    FVM_FTE_JUSTIFY_NONE,     /* Keep natural layout / Без выравнивания. */
    FVM_FTE_JUSTIFY_NONFINAL, /* Wrap lines only / Только строки переноса. */
    FVM_FTE_JUSTIFY_ALL       /* Include the final line / Включая последнюю строку. */
} FVM_FTEJustification;


/* [GC:] EN: Compose like compose_line_atoms, with mode NONFINAL or ALL.
 * Admit horizontal LTR with common shaping policy, mixed admitted font/
 * paint runs, independent ASCII interword spaces and no tabs. NONFINAL
 * expands all nonfinal block lines, including a hard break before more text;
 * mode NONE uses the existing profile.
 * mode outside the enum or null output is invalid. No script callback.
 * Widths (including natural width before expansion) and atoms share one
 * shaped snapshot; unsupported input leaves both outputs unchanged.
 * RU: Как compose_line_atoms, с режимом NONFINAL или ALL. Допускается
 * горизонтальный LTR с общей политикой шейпинга, допустимыми участками
 * шрифта/краски, самостоятельными пробелами ASCII и без табуляции. NONFINAL
 * растягивает все строки, кроме последней в блоке, в том числе перед
 * обязательным разрывом, если далее есть текст; NONE — прежний профиль. Неверный режим или null-выход
 * недопустим. Без гостевых вызовов. Ширина до/после растяжения и атомы из
 * одного снимка шейпинга; при неподдержанном вводе оба выхода неизменны. */
FVM_Result fvm_fte_compose_line_justified(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, int mode, FVM_FTELineLayout *out,
    FVM_FTEAtomTable **atoms);


/* [GC:] EN: Explicit base level 0 (LTR) or 1 (RTL), no tabs or justification
 * for nonzero resolved levels. A uniform-font line may start at any valid
 * boundary using full paragraph context; mixed-face bidi still requires one
 * complete line. Rows use logical UTF-16 order and visual x.
 * Other ownership/rollback rules match compose_line_atoms.
 * RU: Явный базовый уровень 0 (LTR) либо 1 (RTL), без табуляции и выравнивания
 * при ненулевых уровнях. Одношрифтовая строка может начинаться на любой
 * допустимой границе с контекстом полного абзаца; смешанные шрифты bidi пока
 * требуют полной строки. Записи по UTF-16, x визуальный. Владение как у compose_line_atoms. */
FVM_Result fvm_fte_compose_line_bidi(FVM_Context *context, const struct FVM_AVM2Movie *movie,
    FVM_Object *element, size_t start, double width, int fit, int base_level,
    FVM_FTELineLayout *out, FVM_FTEAtomTable **atoms);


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
