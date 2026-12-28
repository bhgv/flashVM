/* Copyright (c) 2026 bhgv
 * EN: Locale-independent lexical admission for the STEP Part 21 subset.
 * RU: Независимый от локали лексический допуск подмножества STEP Part 21.
 */
#include "step_scan.h"
#include <string.h>


/* EN: Set the first failure status; return false. / RU: Записать первую ошибку. */
static int fail(step_scan *s, modelio_step_status status)
{
    s->status = status;
    return 0;
}


/* EN: ASCII letter/digit classifiers for file grammar. / RU: Классы ASCII. */
static int letter(unsigned char c)
{
    return c >= 'A' && c <= 'Z';
}


/* EN: Recognize decimal digits. / RU: Распознать десятичные цифры. */
static int digit(unsigned char c)
{
    return c >= '0' && c <= '9';
}


/* EN: Read next byte or zero at extent. / RU: Следующий байт или нуль на границе. */
static unsigned char peek(const step_scan *s)
{
    return s->pos < s->size ? s->data[s->pos] : 0;
}


/* EN: Check ASCII space from Part 21. / RU: Пробельные символы Part 21. */
static int space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f';
}


/* EN: Ensure a text byte is permitted; NUL and non-ASCII are refused.
 * RU: Проверить текстовый байт; NUL и не-ASCII отклоняются.
 */
static int text_byte(unsigned char c)
{
    return space(c) || (c >= 32 && c <= 126);
}


/* EN: Skip bounded comments and whitespace; stop before next token.
 * RU: Пропустить ограниченные комментарии и пробелы, не поглощая токен.
 */
static int skip(step_scan *s)
{
    size_t start;
    for (;;) {
        while (space(peek(s))) {
            ++s->pos;
        }
        if (peek(s) != '/' || s->size - s->pos < 2 || s->data[s->pos + 1] != '*') {
            return 1;
        }
        start = s->pos;
        s->pos += 2;
        while (s->size - s->pos >= 2 &&
               !(s->data[s->pos] == '*' && s->data[s->pos + 1] == '/')) {
            if (!text_byte(peek(s))) {
                return fail(s, MODELIO_STEP_MALFORMED);
            }
            ++s->pos;
            if (s->pos - start > s->lim->max_token_bytes) {
                return fail(s, MODELIO_STEP_LIMIT);
            }
        }
        if (s->size - s->pos < 2) {
            return fail(s, MODELIO_STEP_MALFORMED);
        }
        s->pos += 2;
        if (s->pos - start > s->lim->max_token_bytes) {
            return fail(s, MODELIO_STEP_LIMIT);
        }
    }
}


/* EN: Read a single-quoted string (doubled quote) or hexadecimal binary token.
 * RU: Прочитать строку (удвоенная кавычка) либо шестнадцатеричный бинарный токен.
 */
static int quoted(step_scan *s, unsigned char quote)
{
    size_t start = s->pos;
    unsigned char c;
    ++s->pos;
    while (s->pos < s->size) {
        c = s->data[s->pos++];
        if (s->pos - start > s->lim->max_token_bytes) {
            return fail(s, MODELIO_STEP_LIMIT);
        }
        if (c == quote) {
            if (quote == '\'' && peek(s) == '\'') {
                ++s->pos;
                continue;
            }
            return 1;
        }
        if (quote == '"') {
            if (!digit(c) && !(c >= 'A' && c <= 'F')) {
                return fail(s, MODELIO_STEP_MALFORMED);
            }
        } else if (!text_byte(c)) {
            return fail(s, MODELIO_STEP_MALFORMED);
        }
    }
    return fail(s, MODELIO_STEP_MALFORMED);
}


/* EN: Read a nonzero reference or definition ID with overflow-safe accumulation.
 * RU: Прочитать положительный ID ссылки или записи без переполнения.
 */
static int reference(step_scan *s)
{
    size_t id = 0;
    size_t value;
    ++s->pos;
    if (!digit(peek(s))) {
        return fail(s, MODELIO_STEP_MALFORMED);
    }
    while (digit(peek(s))) {
        value = (size_t)(peek(s) - '0');
        if (value > s->lim->max_entity_id ||
            id > (s->lim->max_entity_id - value) / 10) {
            return fail(s, MODELIO_STEP_LIMIT);
        }
        id = id * 10 + value;
        ++s->pos;
        if (s->pos - (size_t)(s->token.text - s->data) > s->lim->max_token_bytes) {
            return fail(s, MODELIO_STEP_LIMIT);
        }
    }
    if (id == 0) {
        return fail(s, MODELIO_STEP_MALFORMED);
    }
    s->token.id = id;
    return 1;
}


/* EN: Consume the decimal grammar without numeric conversion; STEPcode validates values.
 * RU: Прочитать десятичную грамматику без преобразования; значения проверяет STEPcode.
 */
static int number(step_scan *s)
{
    size_t digits = 0;
    if (peek(s) == '+' || peek(s) == '-') {
        ++s->pos;
    }
    while (digit(peek(s))) {
        ++s->pos;
        ++digits;
    }
    if (peek(s) == '.') {
        ++s->pos;
        while (digit(peek(s))) {
            ++s->pos;
            ++digits;
        }
    }
    if (!digits) {
        return fail(s, MODELIO_STEP_MALFORMED);
    }
    if (peek(s) == 'E') {
        ++s->pos;
        if (peek(s) == '+' || peek(s) == '-') {
            ++s->pos;
        }
        if (!digit(peek(s))) {
            return fail(s, MODELIO_STEP_MALFORMED);
        }
        while (digit(peek(s))) {
            ++s->pos;
        }
    }
    return 1;
}


/* EN: Advance to the next lexical token with explicit bounds. / RU: Следующий токен с лимитами. */
int step_next(step_scan *s)
{
    size_t start;
    unsigned char c;
    if (s->status != MODELIO_STEP_OK || !skip(s)) {
        return 0;
    }
    start = s->pos;
    s->token.text = s->data + start;
    s->token.id = 0;
    if (start == s->size) {
        s->token.kind = STEP_EOF;
    } else {
        c = peek(s);
        if (letter(c) || c == '_') {
            s->token.kind = STEP_WORD;
            do {
                ++s->pos;
            } while (letter(peek(s)) || digit(peek(s)) || peek(s) == '_' || peek(s) == '-');
        } else if (c == '\'' || c == '"') {
            s->token.kind = c == '\'' ? STEP_STRING : STEP_BINARY;
            if (!quoted(s, c)) {
                return 0;
            }
        } else if (c == '#') {
            s->token.kind = STEP_REF;
            if (!reference(s)) {
                return 0;
            }
        } else if (c == '.' && s->size - start >= 2 && letter(s->data[start + 1])) {
            s->token.kind = STEP_ENUM;
            ++s->pos;
            while (letter(peek(s)) || digit(peek(s)) || peek(s) == '_') {
                ++s->pos;
            }
            if (peek(s) != '.') {
                return fail(s, MODELIO_STEP_MALFORMED);
            }
            ++s->pos;
        } else if (digit(c) || c == '+' || c == '-' || c == '.') {
            s->token.kind = STEP_NUMBER;
            if (!number(s)) {
                return 0;
            }
        } else {
            ++s->pos;
            switch (c) {
                case '(':
                    s->token.kind = STEP_LPAREN;
                    break;
                case ')':
                    s->token.kind = STEP_RPAREN;
                    break;
                case '=':
                    s->token.kind = STEP_EQUAL;
                    break;
                case ',':
                    s->token.kind = STEP_COMMA;
                    break;
                case ';':
                    s->token.kind = STEP_SEMI;
                    break;
                case '$':
                case '*':
                    s->token.kind = STEP_OMIT;
                    break;
                default:
                    return fail(s, text_byte(c) ? MODELIO_STEP_UNSUPPORTED : MODELIO_STEP_MALFORMED);
            }
        }
    }
    s->token.length = s->pos - start;
    if (s->token.length > s->lim->max_token_bytes ||
        ((s->token.kind == STEP_WORD || s->token.kind == STEP_NUMBER ||
          s->token.kind == STEP_ENUM) && s->token.length > MODELIO_STEP_WORD_CEILING)) {
        return fail(s, MODELIO_STEP_LIMIT);
    }
    return 1;
}


/* EN: Match a WORD token byte-for-byte. / RU: Сравнить WORD побайтно. */
int step_is_word(const step_scan *s, const char *word)
{
    size_t length = strlen(word);
    return s->token.kind == STEP_WORD && length == s->token.length &&
           memcmp(word, s->token.text, length) == 0;
}
