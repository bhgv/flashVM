/* Copyright (c) 2026 bhgv
 * EN: Decode entities, paragraphs, breaks, nested colors and underlines in Flash text.
 * RU: Разбор сущностей, абзацев, переносов, цветов и подчёркивания разметки Flash.
 */
#include "text_html.hpp"
#include "text_constants.h"
#include "movieclip_storage.hpp"
#include "../core/numeric_constants.h"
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


/* EN: Recognize the four characters condensed in Flash character data.
 * RU: Определить четыре символа, сжимаемых Flash в текстовых данных. */
bool collapsible(char byte)
{
    return byte == ' ' || byte == '\r' || byte == '\n' || byte == '\t';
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
    unsigned long size; /* Absolute pixel size, zero to inherit. */
    fvm_detail::string face; /* Borrow no source storage after the tag is parsed. */
    unsigned int variant; /* Bold and italic bits inherited from CSS. */
    FVM_TextRangeUnderline underline; /* CSS decoration inherited by child tags. */
};


#include "text_html_font.inc"
#include "text_html_image.inc"
#include "text_html_stylesheet.inc"


/* EN: Independent depths of the HTML tags that add inline decoration.
 * RU: Независимая глубина тегов, добавляющих оформление строки. */
struct InlineStyle
{
    unsigned int underline; /* Number of open U tags. */
    unsigned int bold;      /* Number of open B tags. */
    unsigned int italic;    /* Number of open I tags. */
};


/* EN: Apply an opening/closing tag to depth; report a nesting overflow.
 * RU: Применить открывающий или закрывающий тег к depth с проверкой вложенности. */
bool change_depth(unsigned int &depth, bool closing, bool self_closed)
{
    if (closing)
    {
        if (depth)
        {
            --depth;
        }
    }
    else if (!self_closed)
    {
        if (depth == FVM_TEXT_HTML_MAX_NESTING)
        {
            return false;
        }
        ++depth;
    }
    return true;
}


/* EN: Append size bytes, coalescing adjacent ranges with equal paint and font.
 * RU: Добавить size байтов, объединив соседние участки одинакового стиля. */
FVM_Result append(const char *bytes, size_t size, const FontStyle &style, const InlineStyle &inline_style,
    fvm_detail::vector<char> &plain,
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
    const FVM_TextRangeUnderline decoration =
        inline_style.underline ? FVM_TEXT_UNDERLINE_ON : style.underline;
    const unsigned int variant = style.variant | (inline_style.bold ? FVM_TEXT_FONT_BOLD : 0U) |
        (inline_style.italic ? FVM_TEXT_FONT_ITALIC : 0U);
    if (!runs.empty() && runs.back().rgb == style.rgb && runs.back().underline == decoration &&
        runs.back().size == style.size && runs.back().face == style.face && runs.back().variant == variant)
    {
        runs.back().last = plain.size();
    }
    else
    {
        if (runs.size() >= FVM_TEXT_PATH_RANGE_LIMIT)
        {
            return FVM_UNSUPPORTED;
        }
        const FVM_TextHTMLRun range = {start, plain.size(), style.rgb, decoration, style.size, style.face, variant};
        runs.push_back(range);
    }
    return FVM_OK;
}
}


/* EN/RU: See text_html.hpp. / См. text_html.hpp. */
FVM_Result fvm_text_html_parse(const char *source, size_t size, fvm_detail::vector<char> &plain,
    fvm_detail::vector<FVM_TextHTMLRun> &runs, bool &kerning, FVM_TextHTMLMode mode,
    unsigned long base_size, FVM_TextHTMLBreaks breaks, const FVM_Object *sheet,
    fvm_detail::vector<FVM_TextHTMLImage> *images)
{
    if (size > FVM_TEXT_HTML_MAX_BYTES || fvm_utf8_validate(source, size, 0) != FVM_UTF8_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::vector<FontStyle> styles;
    fvm_detail::vector<fvm_detail::string> tags;
    const FontStyle defaults = {FVM_TEXT_HTML_DEFAULT_RGB, kerning, 0, fvm_detail::string(), 0,
        FVM_TEXT_UNDERLINE_INHERIT};
    styles.push_back(defaults);
    bool observed[2] = {false, false};
    InlineStyle decoration = {0, 0, 0};
    const bool condense = mode == FVM_TEXT_HTML_CONDENSE_SPANS || mode == FVM_TEXT_HTML_CONDENSE_LINES;
    const bool per_line = mode == FVM_TEXT_HTML_CONDENSE_LINES;
    bool space_tail = per_line;
    bool span_text = false;
    bool paragraph = false;
    bool paragraph_open = false;
    const bool legacy_breaks = breaks == FVM_TEXT_HTML_LEGACY_BREAKS;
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
                const bool paragraph_tag = equal(source + name, source + after, "p");
                const bool list_tag = equal(source + name, source + after, "li");
                const bool explicit_break = !close && equal(source + name, source + after, "br");
                const bool as3_break = breaks == FVM_TEXT_HTML_AS3_MULTILINE &&
                    (explicit_break || (paragraph_tag && close && paragraph_open) ||
                     (list_tag && (close || (!plain.empty() && plain.back() != '\r'))));
                const bool font = equal(source + name, source + after, "font");
                const bool self_closed = end > name && source[end - 1] == '/';
                if (!legacy_breaks && !close && equal(source + name, source + after, "img") &&
                    image_attributes(source + after, source + end - (self_closed ? 1 : 0), plain.size(), images))
                {
                    /* EN: An image contributes a size-two space even when whitespace is condensed.
                     * RU: Изображение добавляет пробел размера два даже при сжатии пробелов. */
                    FontStyle marker = styles.back();
                    marker.size = 2;
                    const FVM_Result result = append(" ", 1, marker, decoration, plain, runs);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    observed[marker.kerning] = true;
                    space_tail = true;
                }
                unsigned int *depth = 0;
                if (equal(source + name, source + after, "b"))
                {
                    depth = &decoration.bold;
                }
                else if (equal(source + name, source + after, "i"))
                {
                    depth = &decoration.italic;
                }
                else if (equal(source + name, source + after, "u"))
                {
                    depth = &decoration.underline;
                }
                if (depth)
                {
                    if (!change_depth(*depth, close, self_closed))
                    {
                        return FVM_UNSUPPORTED;
                    }
                }
                else if (font && !sheet)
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
                        styles.push_back(attributes(source + after, source + end, styles.back(), base_size));
                    }
                }
                else if (as3_break || (legacy_breaks && explicit_break))
                {
                    const FVM_Result result = append(as3_break ? "\r" : "\n", 1, styles.back(), decoration, plain, runs);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                    paragraph = false;
                    space_tail = per_line;
                }
                else if (legacy_breaks && paragraph_tag && !plain.empty() && (!condense || close))
                {
                    paragraph = plain.back() != '\n';
                }
                if (paragraph_tag)
                {
                    paragraph_open = !close;
                }
                if (sheet && name < after && !explicit_break && !self_closed &&
                    !equal(source + name, source + after, "img") && source[name] != '!')
                {
                    if (!stylesheet_scope(*sheet, source + name, source + after, source + end,
                        close, font, base_size, styles, tags))
                    {
                        return FVM_UNSUPPORTED;
                    }
                }
                span_text = false;
                offset = end + 1;
                continue;
            }
            /* An incomplete tag is literal to the end of the source.
             * Незавершённый тег остаётся текстом до конца строки. */
            scan_tags = false;
        }
        const bool white = condense && collapsible(byte);
        if (white)
        {
            while (offset < size && collapsible(source[offset]))
            {
                ++offset;
            }
            if (!per_line && !span_text && (offset == size || (scan_tags && source[offset] == '<')))
            {
                continue;
            }
        }
        if (paragraph && (condense || !space(byte)))
        {
            const FVM_Result result = append("\n", 1, styles.back(), decoration, plain, runs);
            if (result != FVM_OK)
            {
                return result;
            }
            paragraph = false;
            space_tail = per_line;
        }
        if (white)
        {
            if (!per_line || !space_tail)
            {
                observed[styles.back().kerning] = true;
                const FVM_Result result = append(" ", 1, styles.back(), decoration, plain, runs);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            space_tail = true;
            continue;
        }

        span_text = true;
        space_tail = false;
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
        if (!legacy_breaks && length == 1 && encoded[0] == '\n')
        {
            encoded[0] = '\r';
        }
        observed[styles.back().kerning] = true;
        const FVM_Result result = append(encoded, length, styles.back(), decoration, plain, runs);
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
