/* Copyright (c) 2026 bhgv
 * EN: Native source coloring for the program editor.
 * RU: Нативная подсветка исходников для редактора программ.
 */
#include "program_syntax.h"
#include <string.h>

enum { Line = 1, Block = 2, Escaped = 128 }; /* Lexer modes in addition to quote bytes. */

static const char limbo_words[] =
    " adt alt array big break byte case chan con continue cyclic do else exit fn for hd if"
    " implement import include int len list load module nil of or pick raises real ref return self"
    " spawn string table tagof tl to type typeof while "; /* Limbo keywords. */
static const char as_words[] =
    " asinc break case catch class const continue default delete do dynamic else extends false finally"
    " for function if implements import in instanceof interface new null package private protected"
    " public return static super switch this throw true try typeof undefined use var void while with "; /* AS keywords. */


/* EN: Recognize identifier bytes, keeping a UTF-8 scalar together.
 * RU: Распознать байты идентификатора без разрыва символа UTF-8. */
static int word_byte(unsigned char byte)
{
    return (byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z') ||
        (byte >= '0' && byte <= '9') || byte == '_' || byte == '$' || byte >= 128;
}


/* EN: Match one complete identifier against the selected language's keywords.
 * RU: Проверить идентификатор целиком по ключевым словам выбранного языка. */
static int keyword(const char *text, size_t size, int limbo)
{
    char word[26];
    if (size > sizeof(word) - 3)
    {
        return 0;
    }
    word[0] = ' ';
    memcpy(word + 1, text, size);
    word[size + 1] = ' ';
    word[size + 2] = 0;
    return strstr(limbo ? limbo_words : as_words, word) != NULL;
}


/* EN/RU: See program_syntax.h. / См. program_syntax.h. */
unsigned fvm_program_lex(const char *text, size_t size, int limbo, unsigned state, char *ink)
{
    size_t i = 0;
    while (i < size)
    {
        const unsigned char c = (unsigned char)text[i];
        const unsigned char next = i + 1 < size ? (unsigned char)text[i + 1] : 0;
        const unsigned mode = state & ~Escaped;
        size_t end = i + 1;
        char color = '0';
        if (mode == Line)
        {
            color = c == '\n' ? '0' : '4';
            if (c == '\n')
            {
                state = 0;
            }
        }
        else if (mode == Block)
        {
            color = '4';
            if (c == '*' && next == '/')
            {
                ++end;
                state = 0;
            }
        }
        else if (mode)
        {
            const int escaped = (state & Escaped) != 0;
            color = '2';
            state = mode;
            if (!escaped && (c == mode || (c == '\n' && mode != '`')))
            {
                state = 0;
            }
            else if (!escaped && c == '\\' && mode != '`')
            {
                state |= Escaped;
            }
        }
        else if ((limbo && c == '#') || (!limbo && c == '/' && (next == '/' || next == '*')))
        {
            color = '4';
            state = !limbo && next == '*' ? Block : Line;
            end += !limbo;
        }
        else if (c == '"' || c == '\'' || (limbo && c == '`'))
        {
            color = '2';
            state = c;
        }
        else if (word_byte(c))
        {
            while (end < size && word_byte((unsigned char)text[end]))
            {
                ++end;
            }
            if (c >= '0' && c <= '9')
            {
                color = '3';
            }
            else if (ink && keyword(text + i, end - i, limbo))
            {
                color = '1';
            }
        }
        if (ink)
        {
            for (; i < end; ++i)
            {
                if (((unsigned char)text[i] & 0xc0U) != 0x80U)
                {
                    *ink++ = color;
                }
            }
        }
        i = end;
    }
    return state;
}
