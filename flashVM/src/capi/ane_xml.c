/* Copyright (c) 2026 bhgv
 * EN: Small lexical reader for the documented ANE XML subset, independent of
 * ActionScript XML objects and their GC. Never resolves entity references.
 * RU: Лексический читатель подмножества XML ANE, независимый от XML-объектов
 * ActionScript и их GC. Никогда не разрешает ссылки на сущности.
 */
#include "ane_xml_private.h"
#include "flashvm/utf8.h"
#include <string.h>


/* EN: Test the four XML spacing bytes.
 * RU: Проверить четыре пробельных байта XML. */
static int spacing(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}


/* EN: Skip consecutive XML spaces in cursor.
 * RU: Пропустить подряд идущие пробелы XML. */
static void spaces(ANE_XML *cursor)
{
    while (cursor->at < cursor->size && spacing(cursor->data[cursor->at]))
    {
        ++cursor->at;
    }
}


/* EN: Compare literal text within cursor bounds; never advance.
 * RU: Сравнить литерал в границах курсора без перемещения. */
int fvm_ane_xml_starts(const ANE_XML *cursor, const char *text)
{
    size_t length = strlen(text);
    return length <= cursor->size - cursor->at &&
        memcmp(cursor->data + cursor->at, text, length) == 0;
}


/* EN: Consume the exact literal at cursor if present.
 * RU: Поглотить точный литерал в позиции курсора при наличии. */
static int take(ANE_XML *cursor, const char *text)
{
    if (!fvm_ane_xml_starts(cursor, text))
    {
        return 0;
    }
    cursor->at += strlen(text);
    return 1;
}


/* EN: Borrow a literal single/double-quoted attribute value; reject markup,
 * entities and newlines rather than normalize them silently.
 * RU: Заимствовать литерал атрибута в одинарных/двойных кавычках; отвергнуть
 * разметку, сущности и переносы строк вместо скрытой нормализации. */
static int quoted(ANE_XML *cursor, FVM_ANESpan *out)
{
    char quote;
    size_t begin;
    if (cursor->at == cursor->size)
    {
        return 0;
    }
    quote = cursor->data[cursor->at++];
    if (quote != '\'' && quote != '"')
    {
        return 0;
    }
    begin = cursor->at;
    while (cursor->at < cursor->size)
    {
        char c = cursor->data[cursor->at];
        if (c == quote)
        {
            out->data = cursor->data + begin;
            out->size = cursor->at++ - begin;
            return 1;
        }
        if (c == '<' || c == '&' || c == '\t' || c == '\r' || c == '\n')
        {
            return 0;
        }
        ++cursor->at;
    }
    return 0;
}


/* EN: Consume one named attribute after XML whitespace.
 * RU: Поглотить один именованный атрибут после пробела XML. */
static int attr(ANE_XML *cursor, const char *name, FVM_ANESpan *out)
{
    size_t before = cursor->at;
    spaces(cursor);
    if (cursor->at == before || !take(cursor, name))
    {
        return 0;
    }
    spaces(cursor);
    if (!take(cursor, "="))
    {
        return 0;
    }
    spaces(cursor);
    return quoted(cursor, out);
}


/* EN: Compare counted span to a non-null literal.
 * RU: Сравнить срез с ненулевым литералом. */
int fvm_ane_span_is(FVM_ANESpan span, const char *literal)
{
    size_t length = strlen(literal);
    return span.size == length && (!length || memcmp(span.data, literal, length) == 0);
}


/* EN: Check XML 1.0 declaration, optionally UTF-8 and standalone.
 * RU: Проверить декларацию XML 1.0, необязательно UTF-8 и standalone. */
static int declaration(ANE_XML *cursor)
{
    FVM_ANESpan field;
    ANE_XML next;
    if (!take(cursor, "<?xml"))
    {
        return 1;
    }
    if (!attr(cursor, "version", &field) || !fvm_ane_span_is(field, "1.0"))
    {
        return 0;
    }
    next = *cursor;
    if (attr(&next, "encoding", &field))
    {
        if (!fvm_ane_span_is(field, "UTF-8") && !fvm_ane_span_is(field, "utf-8"))
        {
            return 0;
        }
        *cursor = next;
    }
    next = *cursor;
    if (attr(&next, "standalone", &field))
    {
        if (!fvm_ane_span_is(field, "yes") && !fvm_ane_span_is(field, "no"))
        {
            return 0;
        }
        *cursor = next;
    }
    spaces(cursor);
    return take(cursor, "?>");
}


/* EN: Initialize cursor only after validating UTF-8 and XML 1.0 characters.
 * RU: Задать курсор только после проверки UTF-8 и символов XML 1.0. */
int fvm_ane_xml_begin(ANE_XML *cursor, const char *data, size_t size)
{
    size_t at = 0;
    while (at < size)
    {
        unsigned long codepoint;
        if (fvm_utf8_read(data, size, &at, &codepoint) != FVM_UTF8_OK ||
            (codepoint < 0x20 && codepoint != 9 && codepoint != 10 &&
                codepoint != 13) || codepoint == 0xfffe || codepoint == 0xffff)
        {
            return 0;
        }
    }
    cursor->data = data;
    cursor->size = size;
    cursor->at = 0;
    if (size >= 3 && memcmp(data, "\xef\xbb\xbf", 3) == 0)
    {
        cursor->at = 3;
    }
    return declaration(cursor);
}


/* EN: Skip whitespace and well-formed comments, rejecting internal "--".
 * RU: Пропустить пробелы и корректные комментарии, отвергнуть внутреннее "--". */
int fvm_ane_xml_skip(ANE_XML *cursor)
{
    for (;;)
    {
        spaces(cursor);
        if (!take(cursor, "<!--"))
        {
            return 1;
        }
        while (cursor->at < cursor->size && !fvm_ane_xml_starts(cursor, "--"))
        {
            ++cursor->at;
        }
        if (!take(cursor, "-->"))
        {
            return 0;
        }
    }
}


/* EN: Parse exact open element and at most one required attribute.
 * RU: Разобрать точное начало элемента и максимум один обязательный атрибут. */
int fvm_ane_xml_open(ANE_XML *cursor, const char *tag, const char *attribute,
    FVM_ANESpan *value, int *empty)
{
    if (!fvm_ane_xml_skip(cursor) || !take(cursor, "<") || !take(cursor, tag))
    {
        return 0;
    }
    if (attribute && !attr(cursor, attribute, value))
    {
        return 0;
    }
    spaces(cursor);
    if (take(cursor, "/>"))
    {
        *empty = 1;
        return 1;
    }
    *empty = 0;
    return take(cursor, ">");
}


/* EN: Parse exactly the named closing element, skipping surrounding comments.
 * RU: Разобрать точный закрывающий элемент, пропуская комментарии. */
int fvm_ane_xml_close(ANE_XML *cursor, const char *tag)
{
    if (!fvm_ane_xml_skip(cursor) || !take(cursor, "</") || !take(cursor, tag))
    {
        return 0;
    }
    spaces(cursor);
    return take(cursor, ">");
}


/* EN: Borrow one trimmed literal text region, rejecting entities and CDATA end.
 * RU: Заимствовать участок текста без крайних пробелов, отвергнуть сущности и конец CDATA. */
int fvm_ane_xml_text(ANE_XML *cursor, FVM_ANESpan *value)
{
    size_t begin;
    size_t end;
    spaces(cursor);
    begin = cursor->at;
    while (cursor->at < cursor->size && cursor->data[cursor->at] != '<')
    {
        if (cursor->data[cursor->at] == '&' || fvm_ane_xml_starts(cursor, "]]>"))
        {
            return 0;
        }
        ++cursor->at;
    }
    end = cursor->at;
    while (end > begin && spacing(cursor->data[end - 1]))
    {
        --end;
    }
    value->data = cursor->data + begin;
    value->size = end - begin;
    return 1;
}


/* EN: Validate dot-delimited decimal components without numeric conversion.
 * RU: Проверить разделённые точками десятичные компоненты без преобразования. */
int fvm_ane_version(FVM_ANESpan span)
{
    size_t i;
    int digit = 0;
    for (i = 0; i < span.size; ++i)
    {
        char c = span.data[i];
        if (c >= '0' && c <= '9')
        {
            digit = 1;
        }
        else if (c == '.' && digit)
        {
            digit = 0;
        }
        else
        {
            return 0;
        }
    }
    return digit;
}


/* EN: Recognize portable token bytes, not a path or a chosen executable.
 * RU: Распознать переносимые байты токена, не путь или выбранный исполняемый файл. */
int fvm_ane_token(FVM_ANESpan span)
{
    size_t i;
    if (!span.size || fvm_ane_span_is(span, ".") || fvm_ane_span_is(span, ".."))
    {
        return 0;
    }
    for (i = 0; i < span.size; ++i)
    {
        char c = span.data[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
        {
            return 0;
        }
    }
    return 1;
}
