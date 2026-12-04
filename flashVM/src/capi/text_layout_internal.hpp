/* Copyright (c) 2026 bhgv
 * EN: Borrow glyph outlines from an immutable layout for display composition.
 * RU: Заимствовать контуры глифов неизменяемой раскладки для отрисовки.
 */
#ifndef FVM_TEXT_LAYOUT_INTERNAL_HPP
#define FVM_TEXT_LAYOUT_INTERNAL_HPP /* Private shaped-layout operations. */

#include "flashvm/text_layout.h"


/* EN: Recognize a mandatory line separator already decoded from UTF-8.
 * RU: Распознать обязательный разделитель строк после декодирования UTF-8. */
inline bool fvm_text_layout_separator(unsigned long codepoint)
{
    return codepoint == 10 || codepoint == 13 || codepoint == 11 || codepoint == 12 ||
        codepoint == 0x85 || codepoint == 0x2028 || codepoint == 0x2029;
}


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


/* EN: Shaped display line and its position in the containing field.
 * RU: Сформированная строка и её позиция в поле. */
struct FVM_TextLayoutPositionedLine
{
    FVM_TextLayout *layout; /* One mutable line holding glyph outlines until a join succeeds. */
    size_t next;            /* Absolute next source byte, after any hard separator. */
    double x;               /* Horizontal shift for center or right alignment in pixels. */
};


/* EN: Stack positioned lines with leading between them. Transfer their
 * outlines only on success. Result clusters still index the original text.
 * RU: Объединить размещённые строки с межстрочным интервалом leading.
 * Передать контуры при успехе. Кластеры сохраняют позиции исходного текста. */
FVM_Result fvm_text_layout_join_lines(const FVM_TextLayoutPositionedLine *lines, size_t count, double leading,
    FVM_TextLayout **out);


/* EN: Classify grapheme ends for one Unicode line with no bidirectional embedding.
 * Fill safe at grapheme ends and, when nonnull, line at permitted line breaks.
 * Each output has one byte per input UTF-8 byte.
 * RU: Разметить границы графем в строке Unicode без уровней вложенности bidi.
 * Отметить в safe концы графем, а в необязательном line границы переноса.
 * Каждый выход содержит один байт на байт входного текста. */
FVM_Result fvm_text_layout_sized_breaks(const char *text, size_t size, char *safe, char *line);

#endif
