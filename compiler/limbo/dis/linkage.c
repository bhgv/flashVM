/* Copyright (c) 2026 bhgv
 * EN: Resolve callable imports and order complete module values for the Dis ABI.
 * RU: Разрешение импорта функций и упорядочивание полных интерфейсов по ABI Dis. */
#include "internal.h"
#include <stdlib.h>
#include <string.h>


/* EN: Resolve one callable without signing its potentially module-typed parameters yet.
 * RU: Разрешить функцию, отложив вычисление сигнатур её модульных параметров. */
static Import *register_import(Compiler *c, Module *module, Token name, Site type)
{
    unsigned index;
    Import *import;
    Function *body = c->current;
    for (index = 0; index < c->import_count; index++)
    {
        import = &c->imports[index];
        if (import->owner == module && token_equal(import->prototype.name, name))
        {
            return import;
        }
    }
    if (c->import_count == IMPORT_LIMIT)
    {
        compiler_error(c, type, "too many callable imports");
        return NULL;
    }
    import = &c->imports[c->import_count];
    c->current = NULL;
    read_prototype(c, module, type, name, 0, &import->prototype);
    c->current = body;
    if (c->error[0])
    {
        return NULL;
    }
    import->owner = module;
    import->site = type;
    c->import_count++;
    return import;
}


/* EN: Register the callable selected at a call site and retain a load-table ordinal.
 * RU: Зарегистрировать вызываемый член и выделить номер интерфейса в таблице load. */
Import *import_function(Compiler *c, Module *module, Token name, Site site)
{
    unsigned ordinal;
    Site type = find_child(find_member(module, name, &ordinal), "Type");
    if (!token_is(first_token(type), "fn"))
    {
        compiler_error(c, site, "unknown function %.*s in %.*s", (int)name.size, name.text,
            (int)module->name.size, module->name.text);
        return NULL;
    }
    if (module->import_index < 0)
    {
        module->import_index = (int)c->load_count++;
    }
    return register_import(c, module, name, type);
}


/* EN: Diagnose ADT methods until their qualified export entries can be serialized.
 * RU: Проверить методы ADT, пока их квалифицированные имена нельзя записать в экспорт. */
static void check_adt_exports(Compiler *c, Site adt)
{
    Site member;
    for (member = child(adt); member.node.kind && !c->error[0]; member = next(member))
    {
        Site type = find_child(find_child(member, "DeclType"), "Type");
        if (token_is(first_token(type), "fn"))
        {
            compiler_error(c, type, "module values with exported ADT methods are unsupported");
        }
    }
}


/* EN: Admit every function of a module that can be passed or returned by a call.
 * RU: Собрать все функции модуля, передаваемого либо возвращаемого вызовом. */
void use_full_interface(Compiler *c, Module *module)
{
    Site top;
    if (module->full_interface)
    {
        return;
    }
    module->full_interface = 1;
    for (top = child(module->members); top.node.kind && !c->error[0]; top = next(top))
    {
        Site decl = declaration(top);
        Site type = find_child(decl, "Type");
        Token first = first_token(decl);
        Cursor names;
        if (token_is(first, "adt"))
        {
            check_adt_exports(c, decl);
            continue;
        }
        if (token_is(first, "con") || token_is(first, "type"))
        {
            continue;
        }
        if (!token_is(first_token(type), "fn"))
        {
            compiler_error(c, top, "module values currently require callable exports");
            return;
        }
        register_import(c, module, first_token(top), type);
        names = cursor(find_child(top, "NamedTop"));
        while (token_is(read_token(&names), ","))
        {
            register_import(c, module, read_token(&names), type);
        }
    }
}


/* EN: Compare callable names in the byte order used for complete Inferno interfaces.
 * RU: Сравнить имена функций в байтовом порядке полных интерфейсов Inferno. */
static int compare_names(const void *a, const void *b)
{
    Token left = (*(Import *const *)a)->prototype.name;
    Token right = (*(Import *const *)b)->prototype.name;
    size_t common = left.size < right.size ? left.size : right.size;
    int order = memcmp(left.text, right.text, common);
    return order ? order : (left.size > right.size) - (left.size < right.size);
}


/* EN: Return one module's selected entries in wire order.
 * RU: Вернуть выбранные функции модуля в порядке двоичного интерфейса. */
unsigned ordered_imports(Compiler *c, Module *module, Import **ordered)
{
    unsigned count = 0;
    unsigned index;
    for (index = 0; index < c->import_count; index++)
    {
        if (c->imports[index].owner == module)
        {
            ordered[count++] = &c->imports[index];
        }
    }
    qsort(ordered, count, sizeof(ordered[0]), compare_names);
    return count;
}


/* EN: Complete structural signatures and assign final sorted NC64 link indices.
 * RU: Вычислить структурные сигнатуры и назначить окончательные индексы NC64. */
int finish_imports(Compiler *c)
{
    Import *ordered[IMPORT_LIMIT];
    unsigned index;
    for (index = 0; index < c->import_count && !c->error[0]; index++)
    {
        Import *import = &c->imports[index];
        sign_function(c, import->site, &import->prototype);
    }
    for (index = 0; index < c->module_count && !c->error[0]; index++)
    {
        unsigned count = ordered_imports(c, &c->modules[index], ordered);
        unsigned member;
        for (member = 0; member < count; member++)
        {
            ordered[member]->index = member;
        }
    }
    return !c->error[0];
}
