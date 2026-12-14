/* Copyright (c) 2026 bhgv
 * EN: Decode the quoted string spelling shared by the FIR and native AS3 grammars.
 * RU: Декодировать общий для грамматик FIR и AS3 строковый литерал.
 */
#ifndef FIR_STRING_LITERAL_H
#define FIR_STRING_LITERAL_H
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
#endif
