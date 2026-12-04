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


/* EN: Join complete LTR lines on a common baseline, transferring their owned outlines
 * only on success. The caller still destroys all segment layouts after return.
 * RU: Объединить строки слева направо на общей базовой линии. Передача контуров
 * выполняется только при успехе. Вызывающий затем освобождает раскладки сегментов. */
FVM_Result fvm_text_layout_join_line(FVM_TextLayout *const *segments, size_t count, FVM_TextLayout **out);


/* EN: Classify grapheme ends for one Unicode line with no bidirectional embedding.
 * Write one byte per text byte, true only at a safe grapheme end.
 * RU: Разметить границы графем в строке Unicode без уровней вложенности bidi.
 * Заполнить по одному байту на байт текста, отмечая только конец графемы. */
FVM_Result fvm_text_layout_sized_breaks(const char *text, size_t size, char *safe);

#endif
