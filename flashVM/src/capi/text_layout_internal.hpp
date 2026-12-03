/* Copyright (c) 2026 bhgv
 * EN: Borrow glyph outlines from an immutable layout for display composition.
 * RU: Заимствовать контуры глифов неизменяемой раскладки для отрисовки.
 */
#ifndef FVM_TEXT_LAYOUT_INTERNAL_HPP
#define FVM_TEXT_LAYOUT_INTERNAL_HPP /* Private shaped-layout operations. */

#include "flashvm/text_layout.h"


/* EN: Append glyph index from layout to path with added field-local shift x/y.
 * If clip is supplied, omit glyphs entirely outside its bounds. The caller
 * supplies a detached writable path. No script runs and no borrow escapes.
 * RU: Добавить глиф index раскладки layout в path со сдвигом x/y поля.
 * При наличии clip пропустить глифы целиком вне его рамки. Вызывающий
 * владеет отдельным доступным на запись контуром. Скрипт не выполняется. */
FVM_Result fvm_text_layout_append_glyph(const FVM_TextLayout *layout, size_t index, double x, double y,
    const FVM_PathBounds *clip, FVM_Path *path);

#endif
