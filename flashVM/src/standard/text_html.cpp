/* Copyright (c) 2026 bhgv
 * EN: Decode the Flash text subset for entities, paragraphs, breaks and nested colors.
 * RU: Разбор сущностей, абзацев, переносов и вложенных цветов текстовой разметки Flash.
 */
#include "text_html.hpp"
#include "text_constants.h"
#include "flashvm/standard_text.h"
#include "flashvm/utf8.h"
#include <cstring>

namespace
{


/* EN: Fold ASCII markup names without changing non-ASCII text.
 * RU: Привести к нижнему регистру ASCII-имена, сохраняя Unicode-текст. */
char lower(char byte)
{
    return byte >= 'A' && byte <= 'Z' ? (char)(byte + ('a' - 'A')) : byte;
}


/* EN: Compare one complete token with a lowercase ASCII name.
 * RU: Сравнить весь токен с именем ASCII в нижнем регистре. */
bool equal(const char *first, const char *last, const char *literal)
{
    for (; first < last && *literal; ++first, ++literal)
    {
        if (lower(*first) != *literal)
        {
            return false;
        }
    }
    return first == last && !*literal;
}


/* EN: Recognize HTML spacing distinct from preserved text characters.
 * RU: Определить разделитель разметки отдельно от символов текста. */
bool space(char byte)
{
    return byte == ' ' || byte == '\r' || byte == '\n' || byte == '\t' || byte == '\f';
}


/* EN: Decode one ASCII digit in a decimal or hexadecimal spelling.
 * RU: Прочитать цифру ASCII в десятичной или шестнадцатеричной записи. */
unsigned digit(char byte)
{
    byte = lower(byte);
    return byte >= '0' && byte <= '9' ? (unsigned)(byte - '0') :
        byte >= 'a' && byte <= 'f' ? (unsigned)(byte - 'a') + 10 : 16;
}


/* EN: Decode common Flash entity names and numeric Unicode scalars.
 * RU: Разобрать обычные символьные сущности и числовые коды Unicode. */
bool entity(const char *first, const char *last, unsigned long &out)
{
    if (first < last && *first == '#')
    {
        ++first;
        unsigned base = 10;
        if (first < last && lower(*first) == 'x')
        {
            ++first;
            base = 16;
        }
        if (first == last)
        {
            return false;
        }
        out = 0;
        for (; first < last; ++first)
        {
            const unsigned next = digit(*first);
            if (next >= base || out > (0x10ffffUL - next) / base)
            {
                return false;
            }
            out = out * base + next;
        }
        return true;
    }
    const char *names[] = {"amp", "lt", "gt", "quot", "apos", "nbsp"};
    const unsigned long values[] = {'&', '<', '>', '"', '\'', 160};
    for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (equal(first, last, names[i]))
        {
            out = values[i];
            return true;
        }
    }
    return false;
}


/* EN: Effective properties of one nested FONT scope.
 * RU: Действующие свойства вложенного FONT. */
struct FontStyle
{
    unsigned long rgb; /* Text color or inherited field ink. */
    bool kerning;      /* Whether adjacent character pairs may be adjusted. */
};


/* EN: Read quoted or unquoted color and kerning attributes from a FONT tag.
 * RU: Прочитать атрибуты цвета и кернинга FONT с кавычками или без. */
FontStyle attributes(const char *first, const char *last, FontStyle inherited)
{
    bool color_seen = false, kerning_seen = false;
    const char *cursor = first;
    while (cursor < last)
    {
        while (cursor < last && space(*cursor))
        {
            ++cursor;
        }
        const char *name = cursor;
        while (cursor < last && !space(*cursor) && *cursor != '=')
        {
            ++cursor;
        }
        const char *end = cursor;
        while (cursor < last && space(*cursor))
        {
            ++cursor;
        }
        if (cursor == last)
        {
            break;
        }
        if (*cursor != '=')
        {
            continue;
        }
        ++cursor;
        while (cursor < last && space(*cursor))
        {
            ++cursor;
        }
        const char quote = cursor < last && (*cursor == '"' || *cursor == '\'') ? *cursor++ : 0;
        const char *value = cursor;
        while (cursor < last && (quote ? *cursor != quote : !space(*cursor)))
        {
            ++cursor;
        }
        if (!color_seen && equal(name, end, "color") && cursor - value == 7 && *value == '#')
        {
            color_seen = true;
            unsigned long color = 0;
            const char *p = value + 1;
            for (; p < cursor; ++p)
            {
                const unsigned nibble = digit(*p);
                if (nibble >= 16)
                {
                    break;
                }
                color = color * 16 + nibble;
            }
            if (p == cursor)
            {
                inherited.rgb = color;
            }
        }
        if (!kerning_seen && equal(name, end, "kerning") && cursor - value == 1 && (*value == '0' || *value == '1'))
        {
            kerning_seen = true;
            inherited.kerning = *value == '1';
        }
        if (quote && cursor < last)
        {
            ++cursor;
        }
    }
    return inherited;
}


/* EN: Append actual text bytes and merge adjacent ranges with the same ink.
 * RU: Добавить байты текста и объединить соседние диапазоны одного цвета. */
FVM_Result append(const char *bytes, size_t size, unsigned long color, fvm_detail::vector<char> &plain,
    fvm_detail::vector<FVM_TextHTMLRun> &runs)
{
    if (size > FVM_TEXT_FIELD_MAX_BYTES - plain.size())
    {
        return FVM_UNSUPPORTED;
    }
    const size_t start = plain.size();
    for (size_t i = 0; i < size; ++i)
    {
        plain.push_back(bytes[i]);
    }
    if (!runs.empty() && runs.back().rgb == color)
    {
        runs.back().last = plain.size();
    }
    else
    {
        if (runs.size() >= FVM_TEXT_PATH_RANGE_LIMIT)
        {
            return FVM_UNSUPPORTED;
        }
        const FVM_TextHTMLRun range = {start, plain.size(), color};
        runs.push_back(range);
    }
    return FVM_OK;
}
}


/* EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_parse(const char *source, size_t size, fvm_detail::vector<char> &plain,
    fvm_detail::vector<FVM_TextHTMLRun> &runs, bool &kerning)
{
    if (size > FVM_TEXT_HTML_MAX_BYTES || fvm_utf8_validate(source, size, 0) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<FontStyle> styles;
    const FontStyle defaults = {FVM_TEXT_HTML_DEFAULT_RGB, kerning};
    styles.push_back(defaults);
    bool observed[2] = {false, false};
    bool paragraph = false;
    bool scan_tags = true;
    size_t offset = 0;
    while (offset < size)
    {
        const size_t start = offset++;
        const char byte = source[start];
        if (byte == '<' && scan_tags)
        {
            size_t end = offset;
            char quote = 0;
            while (end < size && (quote || source[end] != '>'))
            {
                const char next = source[end++];
                if (quote ? next == quote : next == '"' || next == '\'')
                {
                    quote = quote ? 0 : next;
                }
            }
            if (end < size)
            {
                const bool close = offset < end && source[offset] == '/';
                const size_t name = offset + (close ? 1 : 0);
                size_t after = name;
                while (after < end && !space(source[after]) && source[after] != '/')
                {
                    ++after;
                }
                if (equal(source + name, source + after, "font"))
                {
                    if (close && styles.size() > 1)
                    {
                        styles.pop_back();
                    }
                    else if (!close)
                    {
                        if (styles.size() >= FVM_TEXT_HTML_MAX_NESTING)
                        {
                            return FVM_UNSUPPORTED;
                        }
                        styles.push_back(attributes(source + after, source + end, styles.back()));
                    }
                }
                else if (equal(source + name, source + after, "br") && !close)
                {
                    const FVM_Result result = append("\n", 1, styles.back().rgb, plain, runs);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    paragraph = false;
                }
                else if (equal(source + name, source + after, "p") && !plain.empty())
                {
                    paragraph = plain.back() != '\n';
                }
                offset = end + 1;
                continue;
            }
            /* An incomplete tag is literal to the end of the source.
             * Незавершённый тег остаётся текстом до конца строки. */
            scan_tags = false;
        }
        if (paragraph && !space(byte))
        {
            const FVM_Result result = append("\n", 1, styles.back().rgb, plain, runs);
            if (result != FVM_OK)
            {
                return result;
            }
            paragraph = false;
        }

        char encoded[4];
        size_t length = 0;
        if (byte == '&')
        {
            size_t end = offset;
            while (end < size && end - offset < 16 && source[end] != ';' && !space(source[end]))
            {
                ++end;
            }
            unsigned long decoded = 0;
            if (end < size && source[end] == ';' && entity(source + offset, source + end, decoded) &&
                fvm_utf8_write(decoded, encoded, sizeof(encoded), &length) == FVM_UTF8_OK)
            {
                offset = end + 1;
            }
        }
        if (!length)
        {
            encoded[0] = byte;
            length = 1;
        }
        observed[styles.back().kerning] = true;
        const FVM_Result result = append(encoded, length, styles.back().rgb, plain, runs);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (observed[0] != observed[1])
    {
        kerning = observed[1];
    }
    return FVM_OK;
}
