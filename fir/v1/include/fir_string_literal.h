/* Copyright (c) 2026 bhgv
 * EN: Encode and decode the quoted string spelling shared by the FIR and native AS3 grammars.
 * RU: Кодировать и декодировать общий для грамматик FIR и AS3 строковый литерал.
 */
#ifndef FIR_STRING_LITERAL_H
#define FIR_STRING_LITERAL_H
#include <stdio.h>
#include <string.h>


/* EN: Decode the admitted text token into caller-owned capacity at least strlen(text).
 * RU: Декодировать проверенный токен в буфер длиной не менее strlen(text). */
static inline size_t fir_unquote(const char *text, char *out)
{
    size_t used = 0, size = strlen(text);
    for (size_t i = 1; i + 1 < size; ++i)
    {
        char c = text[i];
        if (c == '\\')
        {
            c = text[++i];
            if (c == 'n')
            {
                c = '\n';
            }
            else if (c == 'r')
            {
                c = '\r';
            }
            else if (c == 't')
            {
                c = '\t';
            }
        }
        out[used++] = c;
    }
    out[used] = 0;
    return used;
}


/* EN: Write borrowed, decoded text in the FIR scanner's quoted spelling.
 * RU: Записать заимствованный декодированный текст в кавычках синтаксиса FIR. */
static inline void fir_quote(FILE *out, const char *text)
{
    fputc('"', out);
    for (; *text; ++text)
    {
        switch (*text)
        {
        case '\n':
            fputs("\\n", out);
            break;
        case '\r':
            fputs("\\r", out);
            break;
        case '\t':
            fputs("\\t", out);
            break;
        case '"':
            fputs("\\\"", out);
            break;
        case '\\':
            fputs("\\\\", out);
            break;
        default:
            fputc((unsigned char)*text, out);
            break;
        }
    }
    fputc('"', out);
}
#endif
