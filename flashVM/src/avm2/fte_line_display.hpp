/* Copyright (c) 2026 bhgv
 * [GC:] EN: TextLine display role and traced private snapshot.
 * RU: Роль сцены TextLine и закрытый снимок с отслеживаемыми ссылками.
 */
#ifndef FVM_AVM2_FTE_LINE_DISPLAY_HPP
#define FVM_AVM2_FTE_LINE_DISPLAY_HPP
#include "fte_line_chain.h"
#include "fte_atoms.h"
#include "graphics.hpp"

namespace fvm_avm2
{
enum LineSlot
{
    LineBlock,      /* Owning paragraph / Владелец абзаца. */
    LinePrev,       /* Previous line / Предыдущая строка. */
    LineNext,       /* Following line / Следующая строка. */
    LineValidity,   /* Snapshot validity / Действительность снимка. */
    LineBegin,      /* UTF-16 start / Начало UTF-16. */
    LineLength,     /* UTF-16 count / Длина UTF-16. */
    LineSpecified,  /* Requested width, px / Запрошенная ширина, px. */
    LineAdvance,    /* Logical width, px / Логическая ширина, px. */
    LineAscent,     /* Above baseline, px / Выше базовой линии, px. */
    LineDescent,    /* Below baseline, px / Ниже базовой линии, px. */
    LineHeight,     /* Ascent + descent / Сумма ascent и descent. */
    LineTabs,       /* Tab present / Есть табуляция. */
    LineGraphic,    /* Graphic present / Есть графика. */
    LineUserData,   /* Managed payload / Управляемые данные. */
    LineAtoms,      /* Private packed snapshot / Закрытый плотный снимок. */
    LineUnjustified, /* Natural logical width / Естественная логическая ширина. */
    LineSlots       /* Record length / Длина записи. */
};

/* [GC:] EN: Borrow a rooted line's private record and its preallocated slots.
 * RU: Заимствовать закрытую запись удерживаемой строки и её готовые поля. */
FVM_Object *line_record(FVM_Object *clip);
FVM_Value line_load(FVM_Object *clip, LineSlot slot);
void line_store(FVM_Object *clip, LineSlot slot, const FVM_Value &value);

/* [GC:] EN: Build a detached painted line from an owned layout snapshot.
 * RU: Построить отдельную нарисованную строку из снимка раскладки. */
FVM_Result make_fte_line(FVM_Context *context, FVM_Object *library,
    const FVM_FTELineLayout &layout, const FVM_FTEAtomTable *atoms, FVM_Value &out);

/* [GC:] EN: Copy the detached table into a new private fixed Vector.<Number>.
 * RU: Скопировать независимую таблицу в закрытый фиксированный Vector.<Number>. */
FVM_Result make_fte_atom_vector(FVM_Context *context, const FVM_FTEAtomTable *atoms, FVM_Value &out);

/* EN: Return atom method arity on the native role, or NO_METHOD.
 * RU: Вернуть арность метода атомов нативной роли либо NO_METHOD. */
size_t fte_atom_arity(FVM_Object *clip, const FVM_Value &name);

/* [GC:] EN: Native fixed properties, read/write without dynamic shadowing.
 * RU: Фиксированные нативные свойства, без динамического затенения. */
bool fte_line_property(FVM_Object *clip, const FVM_Value &name);
FVM_Result read_fte_line(FVM_Object *clip, const FVM_Value &name, FVM_Value &out);
FVM_Result write_fte_line(FVM_Object *clip, const FVM_Value &name, const FVM_Value &value);

/* [GC:] EN: Invalidate attached line snapshots after successful edits.
 * RU: Инвалидировать связанные снимки строк после успешных правок. */
void invalidate_fte_block(FVM_Object *block);
void invalidate_fte_element(FVM_Object *element);
}
#endif
