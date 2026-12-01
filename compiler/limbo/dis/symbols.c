/* Copyright (c) 2026 bhgv
 * EN: Write standard .sbl 2.1 source spans and frame symbols for lowered Dis PCs.
 * RU: Запись диапазонов .sbl 2.1 и символов кадров по адресам команд Dis. */
#include "internal.h"
#include <stdlib.h>
#include <string.h>

typedef struct
{
    unsigned line;   /* Physical one-based line number. */
    unsigned column; /* Zero-based Unicode scalar column. */
} Position;


/* EN: Index original byte offsets into physical file positions in one pass.
 * The caller owns the returned array. Source spans use UTF-8 scalar boundaries.
 * RU: Построить индекс положений по исходным байтам за один проход. */
static Position *positions(const LimboTree *tree)
{
    const unsigned char *text = (const unsigned char *)limbo_tree_source(tree);
    size_t size = limbo_tree_size(tree);
    size_t index;
    Position *map = malloc((size + 1) * sizeof(*map));
    Position current = {1, 0};
    if (!map)
    {
        return NULL;
    }
    for (index = 0; index < size; index++)
    {
        unsigned ch = text[index];
        map[index] = current;
        if (ch == '\r' || ch == '\n')
        {
            if (ch == '\r' && text[index + 1] == '\n')
            {
                map[++index] = current;
            }
            current.line++;
            current.column = 0;
        }
        else if ((ch & 0xc0) != 0x80)
        {
            current.column++;
        }
    }
    map[size] = current;
    return map;
}


/* EN: Emit an absolute start and end on the primary file from this site's span.
 * RU: Записать абсолютные начало и конец диапазона в основном файле. */
static void span(FILE *out, const Position *map, Site site)
{
    Position start = map[site.node.begin];
    Position finish = map[site.node.end];
    fprintf(out, "%u.%u,%u.%u ", start.line, start.column, finish.line, finish.column);
}


/* EN: Encode one type and any nested array/tuple/debug member layout.
 * RU: Записать тип и вложенную раскладку массива или кортежа. */
static void symbol_type(FILE *out, const Position *map, Site site, const Type *type)
{
    unsigned index;
    fputc(type->kind == T_REAL ? 'f' : (int)type->kind, out);
    if (type->kind == T_MODULE)
    {
        Token module = type->module->name;
        fprintf(out, "%.*s\n", (int)module.size, module.text);
        span(out, map, site);
        fprintf(out, "0\n");
    }
    else if (type->element)
    {
        symbol_type(out, map, site, type->element);
    }
    else if (type->count)
    {
        if (type->kind == T_ADT)
        {
            fprintf(out, "%.*s->%.*s ", (int)type->module->name.size, type->module->name.text,
                (int)type->name.size, type->name.text);
            span(out, map, site);
            fprintf(out, "%u\n%u\n", type->size, type->count);
        }
        else
        {
            fprintf(out, "%u.%u\n", type->size, type->count);
        }
        for (index = 0; index < type->count; index++)
        {
            if (type->kind == T_ADT)
            {
                Token field = type->field_names[index];
                fprintf(out, "%u:%.*s:", type->offsets[index], (int)field.size, field.text);
            }
            else
            {
                fprintf(out, "%u:t%u:", type->offsets[index], index);
            }
            span(out, map, site);
            symbol_type(out, map, site, type->fields[index]);
            fputc('\n', out);
        }
    }
}


/* EN: Emit the symbols of the specified frame partition in declaration order.
 * RU: Записать имена указанной части кадра в порядке объявлений. */
static void locals(FILE *out, const Position *map, const Function *fn, int parameters)
{
    unsigned index;
    unsigned count = 0;
    for (index = 0; index < fn->local_count; index++)
    {
        count += (fn->locals[index].scope == fn->scope &&
            (unsigned)fn->locals[index].value.offset < fn->prototype.extent) == parameters;
    }
    fprintf(out, "%u\n", count);
    for (index = 0; index < fn->local_count; index++)
    {
        const Local *local = &fn->locals[index];
        int argument = local->scope == fn->scope && (unsigned)local->value.offset < fn->prototype.extent;
        if (argument == parameters)
        {
            fprintf(out, "%d:%.*s:", local->value.offset, (int)local->name.size, local->name.text);
            span(out, map, local->site);
            symbol_type(out, map, local->site, local->value.type);
            fputc('\n', out);
        }
    }
}


/* EN: Serialize compile-unit PC spans and symbols to an owned staging stream.
 * RU: Записать диапазоны команд и символы единицы в промежуточный поток. */
int write_symbols(Compiler *c, FILE *out)
{
    unsigned index;
    const char *path = c->sources[0].path;
    const char *base = strrchr(path, '/');
    Position *map = positions(c->sources[0].tree);
    if (!map)
    {
        compiler_error(c, (Site){0}, "source position allocation failed");
        return 0;
    }
    fprintf(out, "limbo .sbl 2.1\n%.*s\n1\n%s\n%u\n",
        (int)c->implemented->name.size, c->implemented->name.text, base ? base + 1 : path, c->code_count);
    for (index = 0; index < c->code_count; index++)
    {
        span(out, map, c->code[index].site);
        fprintf(out, "%u\n", c->code[index].scope);
    }
    fprintf(out, "0\n%u\n", c->function_count);
    for (index = 0; index < c->function_count; index++)
    {
        const Function *fn = &c->functions[index];
        Token name = fn->prototype.name;
        fprintf(out, "%u:%.*s\n", fn->entry, (int)name.size, name.text);
        locals(out, map, fn, 1);
        locals(out, map, fn, 0);
        symbol_type(out, map, fn->body, fn->prototype.result);
    }
    fprintf(out, "0\n"); /* There are no visible module globals in this profile. */
    free(map);
    return !ferror(out);
}
