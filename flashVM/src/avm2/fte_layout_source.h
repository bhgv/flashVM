/* Copyright (c) 2026 bhgv
 * [GC:] EN: Prepare one styled text source from a rooted FTE content tree.
 * RU: Подготовить стилизованный текстовый источник из удерживаемого дерева FTE.
 */
#ifndef FVM_AVM2_FTE_LAYOUT_SOURCE_H
#define FVM_AVM2_FTE_LAYOUT_SOURCE_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C" {
#endif


/* [GC:] EN: Borrow local rooted content on its owner thread; return counted
 * raw text and a representative TextElement for the shared layout style.
 * A group may contain nested unrotated, unmirrored text leaves with
 * explicit locked formats sharing locale and shaping flags; empty text
 * leaves need no format. Actual font faces, sizes, colors and opacity may differ.
 * A group itself must have no independent style or mirror. Reject graphic
 * elements, incompatible styles, invalid ownership or excessive size. No graph
 * changes or guest calls. Outputs assigned together only on success.
 * The caller roots the returned raw Value immediately, and keeps content
 * rooted to retain the representative leaf. Empty content returns null leaf.
 * RU: Заимствовать локальное удерживаемое содержимое в потоке владельца;
 * вернуть строку с длиной и представительный TextElement для общего стиля.
 * Группа может содержать вложенные неповёрнутые текстовые листья без зеркал,
 * с явными заблокированными форматами общей локали и флагов; пустым
 * листьям формат не нужен. Шрифты, размеры, цвет и прозрачность могут отличаться.
 * Сама группа без отдельного стиля/зеркала. Отклонить графику, несовместимые стили,
 * неверное владение или чрезмерный размер. Без правок графа/гостевых вызовов.
 * Записать выходы совместно только при успехе. Вызывающий сразу удерживает
 * raw Value и сохраняет корень content для листа. Пустое содержимое — null leaf. */
FVM_Result fvm_fte_layout_source(FVM_Context *context, FVM_Object *content,
    FVM_Value *raw, FVM_Object **leaf);

#ifdef __cplusplus
}
#endif
#endif
