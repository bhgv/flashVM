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


typedef struct
{
    Compiler *compiler;             /* Source owners valid throughout serialization. */
    unsigned tagged[TYPE_LIMIT];    /* One-based type table entries for tagged ADTs. */
    Position *maps[SOURCE_LIMIT];   /* Owned maps, allocated when first referenced. */
} SymbolSources;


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


/* EN: Emit absolute endpoints in the source file that owns the site.
 * RU: Записать абсолютные координаты в файле, которому принадлежит узел. */
static void span(FILE *out, SymbolSources *sources, Site site)
{
    Compiler *c = sources->compiler;
    unsigned file;
    for (file = 0; file < c->source_count; file++)
    {
        if (c->sources[file].tree == site.tree)
        {
            Position *map = sources->maps[file];
            if (!map)
            {
                map = positions(site.tree);
                if (!map)
                {
                    break;
                }
                sources->maps[file] = map;
            }
            fprintf(out, "%u:%u.%u,%u:%u.%u ", file, map[site.node.begin].line,
                map[site.node.begin].column, file, map[site.node.end].line, map[site.node.end].column);
            return;
        }
    }
    compiler_error(c, site, "cannot map symbol to a source file");
}


/* EN: Encode one type and any nested array/tuple/debug member layout.
 * RU: Записать тип и вложенную раскладку массива или кортежа. */
static void symbol_type(FILE *out, SymbolSources *sources, Site site, const Type *type)
{
    unsigned index;
    if (type->tag_count || type->parent)
    {
        const Type *base = type->parent ? type->parent : type;
        fprintf(out, "@%u\n", sources->tagged[base - sources->compiler->types] - 1);
        return;
    }
    fputc(type->kind == T_REAL ? 'f' : (int)type->kind, out);
    if (type->kind == T_MODULE)
    {
        Token module = type->module->name;
        fprintf(out, "%.*s\n", (int)module.size, module.text);
        span(out, sources, site);
        fprintf(out, "0\n");
    }
    else if (type->element)
    {
        symbol_type(out, sources, site, type->element);
    }
    else if (type->count)
    {
        if (type->kind == T_ADT)
        {
            fprintf(out, "%.*s->%.*s ", (int)type->module->name.size, type->module->name.text,
                (int)type->name.size, type->name.text);
            span(out, sources, site);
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
            span(out, sources, site);
            symbol_type(out, sources, site, type->fields[index]);
            fputc('\n', out);
        }
    }
}


/* EN: Write the selected range of fields in one tagged type or variant layout.
 * RU: Записать поля из выбранного диапазона размеченного ADT или варианта. */
static void tagged_fields(FILE *out, SymbolSources *sources, const Type *type, Site site, unsigned first)
{
    unsigned index;
    fprintf(out, "%u\n", type->count - first);
    for (index = first; index < type->count; index++)
    {
        Token name = type->field_names[index];
        fprintf(out, "%u:%.*s:", type->offsets[index], (int)name.size, name.text);
        span(out, sources, site);
        symbol_type(out, sources, site, type->fields[index]);
        fputc('\n', out);
    }
}


/* EN: Number tagged declarations before writing their SBL definitions.
 * RU: Пронумеровать размеченные объявления перед записью их определений SBL. */
static void tagged_types(FILE *out, SymbolSources *sources)
{
    Compiler *c = sources->compiler;
    unsigned index;
    unsigned count = 0;
    for (index = 0; index < c->type_count; index++)
    {
        if (c->types[index].tag_count)
        {
            sources->tagged[index] = ++count;
        }
    }
    fprintf(out, "%u\n", count);
    for (index = 0; index < c->type_count; index++)
    {
        const Type *type = &c->types[index];
        const Type *previous = NULL;
        unsigned tag;
        if (!type->tag_count)
        {
            continue;
        }
        fputc('p', out);
        if (type->module != c->implemented)
        {
            Token module = type->module->name;
            fprintf(out, "%.*s->", (int)module.size, module.text);
        }
        fprintf(out, "%.*s ", (int)type->name.size, type->name.text);
        span(out, sources, type->declaration);
        fprintf(out, "%u\n", type->size);
        tagged_fields(out, sources, type, type->declaration, 0);
        fprintf(out, "%u\n", type->tag_count);
        for (tag = 0; tag < type->tag_count; tag++)
        {
            const PickTag *item = &type->tags[tag];
            fprintf(out, "%.*s:", (int)item->name.size, item->name.text);
            span(out, sources, item->site);
            if (item->layout == previous)
            {
                fputc('\n', out);
                continue;
            }
            previous = item->layout;
            fprintf(out, "%u\n", previous->size);
            tagged_fields(out, sources, previous, item->site, type->count);
        }
    }
}


/* EN: Emit the symbols of the specified frame partition in declaration order.
 * RU: Записать имена указанной части кадра в порядке объявлений. */
static void locals(FILE *out, SymbolSources *sources, const Function *fn, int parameters)
{
    unsigned index;
    unsigned count = 0;
    for (index = 0; index < fn->local_count; index++)
    {
        count += fn->locals[index].value.mode != ABSENT && (fn->locals[index].scope == fn->scope &&
            (unsigned)fn->locals[index].value.offset < fn->prototype.extent) == parameters;
    }
    fprintf(out, "%u\n", count);
    for (index = 0; index < fn->local_count; index++)
    {
        const Local *local = &fn->locals[index];
        int argument = local->scope == fn->scope && (unsigned)local->value.offset < fn->prototype.extent;
        if (local->value.mode != ABSENT && argument == parameters)
        {
            fprintf(out, "%d:%.*s:", local->value.offset, (int)local->name.size, local->name.text);
            span(out, sources, local->site);
            symbol_type(out, sources, local->site, local->value.type);
            fputc('\n', out);
        }
    }
}


/* EN: Serialize compile-unit PC spans and symbols to an owned staging stream.
 * RU: Записать диапазоны команд и символы единицы в промежуточный поток. */
int write_symbols(Compiler *c, FILE *out)
{
    unsigned index;
    SymbolSources storage = {0};
    SymbolSources *sources = &storage;
    sources->compiler = c;
    fprintf(out, "limbo .sbl 2.1\n%.*s\n%u\n",
        (int)c->implemented->name.size, c->implemented->name.text, c->source_count);
    for (index = 0; index < c->source_count; index++)
    {
        const char *path = c->sources[index].path;
        const char *base = strrchr(path, '/');
        fprintf(out, "%s\n", base ? base + 1 : path);
    }
    fprintf(out, "%u\n", c->code_count);
    for (index = 0; index < c->code_count; index++)
    {
        span(out, sources, c->code[index].site);
        fprintf(out, "%u\n", c->code[index].scope);
    }
    tagged_types(out, sources);
    fprintf(out, "%u\n", c->function_count);
    for (index = 0; index < c->function_count; index++)
    {
        const Function *fn = &c->functions[index];
        Token name = fn->prototype.name;
        fprintf(out, "%u:%.*s\n", fn->entry, (int)name.size, name.text);
        locals(out, sources, fn, 1);
        locals(out, sources, fn, 0);
        symbol_type(out, sources, fn->body, fn->prototype.result);
    }
    fprintf(out, "%u\n", c->global_count);
    for (index = 0; index < c->global_count; index++)
    {
        const Local *item = &c->globals[index];
        fprintf(out, "%d:%.*s:", item->value.offset, (int)item->name.size, item->name.text);
        span(out, sources, item->site);
        symbol_type(out, sources, item->site, item->value.type);
        fputc('\n', out);
    }
    for (index = 0; index < c->source_count; index++)
    {
        free(sources->maps[index]);
    }
    return !c->error[0] && !ferror(out);
}
