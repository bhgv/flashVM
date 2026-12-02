/* Copyright (c) 2026 bhgv
 * EN: Adapt generated source syntax errors to the bounded compiler diagnostic.
 * RU: Преобразование синтаксических ошибок генератора в диагностику компилятора.
 */
static const char *const syntax_messages[] = { /* Coco/R messages indexed by parser code. */
#include "src1e.h"
};


/* EN: Report the first parser error. code identifies the generated text;
 * line/column and UTF-8 byte offset are supplied by the scanner. Borrow
 * the current token extent, with an empty span at EOF.
 * RU: Записать первую ошибку парсера. code задаёт текст генератора, строка,
 * столбец и байтовая позиция UTF-8 получены от сканера. Диапазон соответствует
 * текущему токену и пуст для EOF. */
static void report(int code, int line, int column, long offset)
{
    const char *detail = "unexpected token";
    if (code >= 0 && (size_t)code < sizeof(syntax_messages) / sizeof(syntax_messages[0]))
    {
        detail = syntax_messages[code];
    }
    size_t length = S_NextLen > 0 ? (size_t)S_NextLen : 0;
    if (offset >= 0 && (size_t)offset == source_length)
    {
        length = 0;
    }
    char message[192];
    snprintf(message, sizeof(message), "source:%d:%d: syntax E%d (byte %ld): %s", line, column, code, offset, detail);
    source_error(FIR_DIAG_SYNTAX, code, offset, length, message);
}
