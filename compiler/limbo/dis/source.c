/* Copyright (c) 2026 bhgv
 * EN: Borrow Coco/R production views and recover terminals between child spans.
 * RU: Доступ к узлам Coco/R и терминалам между дочерними диапазонами. */
#include "internal.h"
#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>


/* EN: Copy node index from tree; the returned site borrows the tree.
 * RU: Скопировать узел index из tree; результат заимствует дерево. */
static Site site_at(const LimboTree *tree, size_t index)
{
    Site out = {0};
    out.tree = tree;
    limbo_tree_node(tree, index, &out.node);
    return out;
}


/* EN: Borrow the root of an existing tree. RU: Взять корневой узел дерева. */
Site root_site(const LimboTree *tree)
{
    return site_at(tree, 0);
}


/* EN: Borrow the first child of site, or an empty site.
 * RU: Взять первый дочерний узел site или пустой узел. */
Site child(Site site)
{
    return site_at(site.tree, site.node.kind ? site.node.first_child : SIZE_MAX);
}


/* EN: Borrow the next sibling of site, or an empty site.
 * RU: Взять следующий соседний узел site или пустой узел. */
Site next(Site site)
{
    return site_at(site.tree, site.node.kind ? site.node.next_sibling : SIZE_MAX);
}


/* EN: Compare site with the given grammar production name.
 * RU: Сравнить имя правила узла site с kind. */
int is_site(Site site, const char *kind)
{
    return site.node.kind && !strcmp(site.node.kind, kind);
}


/* EN: Find a direct child with the given production name; absence is empty.
 * RU: Найти прямой дочерний узел указанного правила; иначе вернуть пустой узел. */
Site find_child(Site site, const char *kind)
{
    Site found;
    for (found = child(site); found.node.kind; found = next(found))
    {
        if (is_site(found, kind))
        {
            break;
        }
    }
    return found;
}


/* EN: Borrow the original bytes within site. RU: Взять байты диапазона site. */
Cursor cursor(Site site)
{
    return (Cursor){limbo_tree_source(site.tree), site.node.begin, site.node.end};
}


/* EN: Borrow the gap between adjacent production spans in one source.
 * RU: Взять промежуток между соседними диапазонами одного источника. */
Cursor between(Site left, Site right)
{
    return (Cursor){limbo_tree_source(left.tree), left.node.end, right.node.begin};
}


/* EN: Advance past whitespace and line comments in a bounded source span.
 * RU: Пропустить пробелы и комментарии до конца диапазона. */
static void skip_trivia(Cursor *input)
{
    while (input->at < input->end)
    {
        unsigned char ch = (unsigned char)input->text[input->at];
        if (isspace(ch))
        {
            input->at++;
        }
        else if (ch == '#')
        {
            while (input->at < input->end && input->text[input->at] != '\n' && input->text[input->at] != '\r')
            {
                input->at++;
            }
        }
        else
        {
            break;
        }
    }
}


/* EN: Accept ASCII identifier bytes and already parsed UTF-8 bytes.
 * RU: Допустить ASCII-байты имени и проверенные парсером байты UTF-8. */
static int name_byte(unsigned char byte)
{
    return isalnum(byte) || byte == '_' || byte >= 128;
}


/* EN: Recover one terminal from a tree span or inter-child gap; borrow its bytes.
 * Grammar decisions remain with the Coco/R parser.
 * RU: Взять байты одного терминала из узла или промежутка; грамматику проверяет Coco/R. */
Token read_token(Cursor *input)
{
    static const char *const pairs[] = {"->", ":=", "++", "--", "+=", "-=", "*=", "/=", "%=", "&=", "|=",
        "^=", "<-", "==", "!=", "<=", ">=", "<<", ">>", "&&", "||", "::", "=>", "**"};
    size_t i;
    size_t start;
    unsigned char head;
    skip_trivia(input);
    if (input->at >= input->end)
    {
        return (Token){"", 0};
    }
    start = input->at++;
    head = (unsigned char)input->text[start];
    if (head == '"' || head == '\'')
    {
        while (input->at < input->end)
        {
            unsigned char ch = (unsigned char)input->text[input->at++];
            if (ch == head)
            {
                break;
            }
            if (ch == '\\' && input->at < input->end)
            {
                input->at++;
            }
        }
    }
    else if (name_byte(head))
    {
        int numeric = isdigit(head);
        while (input->at < input->end)
        {
            unsigned char ch = (unsigned char)input->text[input->at];
            unsigned char before = (unsigned char)input->text[input->at - 1];
            if (numeric && (ch == '+' || ch == '-') && (before == 'e' || before == 'E'))
            {
                input->at++;
            }
            else if (name_byte(ch) || (numeric && ch == '.'))
            {
                input->at++;
            }
            else
            {
                break;
            }
        }
    }
    else if (input->at < input->end)
    {
        for (i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++)
        {
            if (!memcmp(input->text + start, pairs[i], 2))
            {
                input->at++;
                if ((head == '<' || head == '>' || head == '*') &&
                    (input->text[start + 1] == (char)head ||
                        (head == '<' && input->text[start + 1] == '-')) && input->at < input->end &&
                    input->text[input->at] == '=')
                {
                    input->at++;
                }
                break;
            }
        }
    }
    return (Token){input->text + start, input->at - start};
}


/* EN: Borrow the first terminal of site. RU: Взять первый терминал узла. */
Token first_token(Site site)
{
    Cursor input = cursor(site);
    return read_token(&input);
}


/* EN: Compare token with a terminated spelling. RU: Сравнить токен со строкой. */
int token_is(Token token, const char *spelling)
{
    size_t size = strlen(spelling);
    return token.size == size && size && !memcmp(token.text, spelling, size);
}


/* EN: Compare counted token spellings. RU: Сравнить два токена по байтам. */
int token_equal(Token left, Token right)
{
    return left.size && left.size == right.size && !memcmp(left.text, right.text, left.size);
}


/* EN: Recognize the shape of an already parsed identifier (keywords checked by callers).
 * RU: Проверить вид разобранного идентификатора; ключевые слова проверяет вызывающий. */
int token_name(Token token)
{
    return token.size && token.size < NAME_LIMIT && !isdigit((unsigned char)token.text[0]) &&
        name_byte((unsigned char)token.text[0]);
}


/* EN: Keep the first compiler diagnostic with its borrowed source site.
 * RU: Запомнить первую диагностику компилятора с исходной позицией. */
void compiler_error(Compiler *c, Site site, const char *format, ...)
{
    va_list arguments;
    if (!c->error[0])
    {
        c->error_site = site;
        va_start(arguments, format);
        vsnprintf(c->error, sizeof(c->error), format, arguments);
        va_end(arguments);
    }
}


/* EN: Encode one valid nonzero scalar at output and return the number of bytes.
 * RU: Записать допустимый ненулевой символ в output и вернуть число байтов. */
static size_t encode_utf8(char *output, unsigned scalar)
{
    if (scalar < 0x80)
    {
        output[0] = (char)scalar;
        return 1;
    }
    if (scalar < 0x800)
    {
        output[0] = (char)(0xc0 | (scalar >> 6));
        output[1] = (char)(0x80 | (scalar & 63));
        return 2;
    }
    output[0] = (char)(0xe0 | (scalar >> 12));
    output[1] = (char)(0x80 | ((scalar >> 6) & 63));
    output[2] = (char)(0x80 | (scalar & 63));
    return 3;
}


/* EN: Decode four hexadecimal escape digits from text, using zero for invalid escapes.
 * RU: Декодировать четыре шестнадцатеричные цифры; вернуть ноль при ошибке. */
static unsigned hex_scalar(const char *text)
{
    unsigned out = 0;
    unsigned i;
    for (i = 0; i < 4; i++)
    {
        unsigned char ch = (unsigned char)text[i];
        if (!isxdigit(ch))
        {
            return 0;
        }
        out = (out << 4) + (isdigit(ch) ? ch - '0' : tolower(ch) - 'a' + 10);
    }
    return out;
}


/* EN: Decode a quoted token from site to owned UTF-8 with a counted length.
 * Embedded NUL and invalid escapes are diagnosed before allocation is published.
 * RU: Декодировать кавычечный токен в отдельную строку UTF-8 с длиной. */
char *read_string(Compiler *c, Site site, Token token, size_t *length)
{
    const char *escapes = "abfnrtv\\\"'";
    const char *decoded = "\a\b\f\n\r\t\v\\\"'";
    size_t i;
    size_t used = 0;
    char *result;
    if (token.size < 2)
    {
        compiler_error(c, site, "expected a quoted literal");
        return NULL;
    }
    result = malloc(token.size);
    if (!result)
    {
        compiler_error(c, site, "string allocation failed");
        return NULL;
    }
    for (i = 1; i + 1 < token.size; i++)
    {
        unsigned char ch = (unsigned char)token.text[i];
        if (ch == '\\')
        {
            const char *escape;
            ch = (unsigned char)token.text[++i];
            escape = strchr(escapes, ch);
            if (ch && escape)
            {
                ch = (unsigned char)decoded[escape - escapes];
            }
            else if (ch == 'u' && i + 5 < token.size)
            {
                unsigned scalar = hex_scalar(token.text + i + 1);
                if (!scalar || (scalar >= 0xd800 && scalar <= 0xdfff))
                {
                    break;
                }
                used += encode_utf8(result + used, scalar);
                i += 4;
                continue;
            }
            else
            {
                break;
            }
        }
        result[used++] = (char)ch;
    }
    if (i + 1 != token.size)
    {
        free(result);
        compiler_error(c, site, "invalid or unsupported escape in literal");
        return NULL;
    }
    result[used] = 0;
    *length = used;
    return result;
}


/* EN: Open, parse and retain path in c. Return its index, or -1 on failure.
 * An absent file permits include lookup to try the next directory.
 * RU: Открыть, разобрать и сохранить path. Вернуть индекс или -1 при ошибке. */
int read_source(Compiler *c, const char *path)
{
    const size_t limit = 2U * 1024 * 1024;
    unsigned index;
    LimboDiagnostic diagnostic;
    FILE *input;
    char *data;
    char *copy;
    size_t length;
    int bad;
    for (index = 0; index < c->source_count; index++)
    {
        if (!strcmp(c->sources[index].path, path))
        {
            return (int)index;
        }
    }
    input = fopen(path, "rb");
    if (!input)
    {
        if (errno != ENOENT && errno != ENOTDIR)
        {
            compiler_error(c, (Site){0}, "%s: %s", path, strerror(errno));
        }
        return -1;
    }
    data = malloc(limit + 1);
    copy = malloc(strlen(path) + 1);
    if (!data || !copy || c->source_count == SOURCE_LIMIT)
    {
        fclose(input);
        free(data);
        free(copy);
        compiler_error(c, (Site){0}, "%s: source storage exhausted", path);
        return -1;
    }
    length = fread(data, 1, limit + 1, input);
    bad = ferror(input);
    bad |= fclose(input) != 0;
    if (bad || length > limit)
    {
        compiler_error(c, (Site){0}, "%s: unreadable source or size exceeds 2 MiB", path);
    }
    else if (!limbo_tree_parse(data, length, &c->sources[index].tree, &diagnostic))
    {
        compiler_error(c, (Site){0}, "%s:%d:%d: %s", path, diagnostic.line, diagnostic.column, diagnostic.message);
    }
    free(data);
    if (c->error[0])
    {
        free(copy);
        return -1;
    }
    strcpy(copy, path);
    c->sources[index].path = copy;
    c->source_count++;
    return (int)index;
}
