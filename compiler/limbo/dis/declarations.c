/* Copyright (c) 2026 bhgv
 * EN: Resolve includes, module members, body definitions and callable imports.
 * RU: Разрешение include, членов модулей, тел функций и импорта вызовов. */
#include "internal.h"
#include <stdlib.h>
#include <string.h>


/* EN: Search previously collected module declarations by exact spelling.
 * RU: Найти собранное объявление модуля по точному имени. */
Module *find_module(Compiler *c, Token name)
{
    unsigned index;
    for (index = 0; index < c->module_count; index++)
    {
        if (token_equal(c->modules[index].name, name))
        {
            return &c->modules[index];
        }
    }
    return NULL;
}


/* EN: Find a resolved local function, including forward declarations by body.
 * RU: Найти функцию данной единицы, в том числе определённую дальше по тексту. */
Function *find_function(Compiler *c, Token name)
{
    unsigned index;
    for (index = 0; index < c->function_count; index++)
    {
        if (token_equal(c->functions[index].prototype.name, name))
        {
            return &c->functions[index];
        }
    }
    return NULL;
}


/* EN: Expose the type or constant expression nested in a declaration.
 * RU: Найти тип или выражение константы в объявлении. */
Site declaration(Site top)
{
    return find_child(find_child(find_child(top, "NamedTop"), "DeclarationTail"), "DeclType");
}


/* EN: Find a declaration and its ordinal in a list of sibling Top nodes.
 * RU: Найти член модуля и его порядковый номер в группе (значение iota). */
static Site find_in(Site top, Token name, unsigned *ordinal)
{
    for (; top.node.kind; top = next(top))
    {
        Site named = find_child(top, "NamedTop");
        Cursor names = cursor(top);
        if (!named.node.kind)
        {
            continue;
        }
        unsigned index = 0;
        names.end = named.node.begin;
        if (token_equal(read_token(&names), name))
        {
            *ordinal = 0;
            return declaration(top);
        }
        names = cursor(named);
        while (token_is(read_token(&names), ","))
        {
            index++;
            if (token_equal(read_token(&names), name))
            {
                *ordinal = index;
                return declaration(top);
            }
        }
    }
    return (Site){0};
}


/* EN: Find a member declared within the selected module interface.
 * RU: Найти член, объявленный внутри интерфейса указанного модуля. */
Site find_member(Module *module, Token name, unsigned *ordinal)
{
    return find_in(child(module->members), name, ordinal);
}


/* EN: Find a declaration from the implemented interface or a file-scope declaration.
 * RU: Найти объявление в собственном интерфейсе или на уровне файла. */
Site own_member(Compiler *c, Token name, unsigned *ordinal)
{
    unsigned index;
    Site member = find_member(c->implemented, name, ordinal);
    for (index = 0; !member.node.kind && index < c->source_count; index++)
    {
        member = find_in(child(root_site(c->sources[index].tree)), name, ordinal);
    }
    return member;
}


/* EN: Record a module header for deferred member resolution, rejecting duplicates.
 * RU: Зарегистрировать объявление модуля для разрешения членов, проверив дубликаты. */
static void add_module(Compiler *c, Site top, Site members)
{
    Token name = first_token(top);
    Module *module;
    if (!token_name(name) || c->module_count == MODULE_LIMIT)
    {
        compiler_error(c, top, "invalid module name or too many module declarations");
        return;
    }
    if (find_module(c, name))
    {
        compiler_error(c, top, "duplicate module %.*s", (int)name.size, name.text);
        return;
    }
    module = &c->modules[c->module_count++];
    module->name = name;
    module->members = members;
    module->import_index = -1;
}


/* EN: Concatenate a counted directory prefix and file name, then try the result.
 * RU: Соединить путь к каталогу и имя файла и попытаться открыть результат. */
static int try_include(Compiler *c, const char *directory, size_t length, const char *name)
{
    size_t size = strlen(name);
    char *full;
    int index;
    while (!strncmp(name, "./", 2))
    {
        name += 2;
        size -= 2;
    }
    if (size > SIZE_MAX - length - 2)
    {
        compiler_error(c, (Site){0}, "include path is too long");
        return -1;
    }
    full = malloc(length + size + 2);
    if (!full)
    {
        compiler_error(c, (Site){0}, "include path allocation failed");
        return -1;
    }
    if (length)
    {
        memcpy(full, directory, length);
        if (full[length - 1] != '/')
        {
            full[length++] = '/';
        }
    }
    memcpy(full + length, name, size + 1);
    index = read_source(c, full);
    free(full);
    return index;
}


/* EN: Decode the checked include token and search the source directory, then -I.
 * RU: Прочитать имя include и искать рядом с исходником, затем в каталогах -I. */
static int include_file(Compiler *c, Source *source, Site top)
{
    Cursor input = cursor(top);
    char *name;
    size_t size;
    const char *slash = strrchr(source->path, '/');
    unsigned index;
    int file;
    read_token(&input);
    name = read_string(c, top, read_token(&input), &size);
    if (!name)
    {
        return -1;
    }
    file = name[0] == '/' ? read_source(c, name) : try_include(c, source->path,
        slash ? (size_t)(slash - source->path) + 1 : 0, name);
    for (index = 0; file < 0 && !c->error[0] && name[0] != '/' && index < c->include_count; index++)
    {
        file = try_include(c, c->includes[index], strlen(c->includes[index]), name);
    }
    if (file < 0)
    {
        compiler_error(c, top, "cannot find include %s", name);
    }
    free(name);
    return file;
}


/* EN: Collect module declarations along include edges exactly once per spelled path.
 * Refuse nested implementations and report cycles before using partial declarations.
 * RU: Собрать объявления из include и сообщить о цикле или вложенной реализации. */
static void collect(Compiler *c, unsigned index)
{
    Site top;
    Source *source = &c->sources[index];
    if (source->collecting || source->collected)
    {
        return;
    }
    source->collecting = 1;
    top = child(root_site(source->tree));
    if (is_site(top, "Names"))
    {
        if (index)
        {
            compiler_error(c, top, "included files must contain declarations only");
        }
        top = next(top);
    }
    for (; top.node.kind && !c->error[0]; top = next(top))
    {
        Site decl = declaration(top);
        Token head = first_token(decl);
        if (token_is(first_token(top), "include"))
        {
            int included = include_file(c, source, top);
            if (included >= 0)
            {
                if (c->sources[included].collecting)
                {
                    compiler_error(c, top, "include cycle through %s", c->sources[included].path);
                }
                else
                {
                    collect(c, (unsigned)included);
                }
            }
        }
        else if (token_is(head, "module"))
        {
            add_module(c, top, decl);
        }
        else if (!token_is(head, "con") && !token_is(head, "adt") &&
            !find_child(decl, "Type").node.kind &&
            !find_child(find_child(top, "NamedTop"), "FunctionTail").node.kind)
        {
            compiler_error(c, top, "unsupported file-scope declaration");
        }
    }
    source->collecting = 0;
    source->collected = 1;
}


/* EN: Read function bodies and signatures before lowering any call sites.
 * RU: Прочитать тела и сигнатуры до трансляции мест вызова. */
static void add_functions(Compiler *c, Site top)
{
    for (; top.node.kind && !c->error[0]; top = next(top))
    {
        Site named = find_child(top, "NamedTop");
        Site tail = find_child(named, "FunctionTail");
        Token name = first_token(top);
        Function *fn;
        Cursor prefix = cursor(named);
        if (!tail.node.kind)
        {
            continue;
        }
        prefix.end = tail.node.begin;
        if (!token_name(name) || read_token(&prefix).size || find_function(c, name) ||
            variable(c, name).type || find_module(c, name) ||
            c->function_count == FUNCTION_LIMIT)
        {
            compiler_error(c, top, "duplicate or unsupported function definition");
            return;
        }
        fn = &c->functions[c->function_count];
        if (!read_prototype(c, c->implemented, tail, name, 0, &fn->prototype))
        {
            return;
        }
        if (fn->prototype.variadic)
        {
            compiler_error(c, top, "variadic function definitions are unsupported");
            return;
        }
        fn->body = find_child(tail, "Block");
        fn->descriptor = ++c->function_count;
    }
}


/* EN: Check an implemented function against its exported prototype and mark it public.
 * RU: Проверить определение по объявлению интерфейса и отметить его экспортируемым. */
static void export_function(Compiler *c, Site type, Token name)
{
    Prototype declared;
    Function *fn = find_function(c, name);
    if (!fn)
    {
        compiler_error(c, type, "export %.*s has no definition", (int)name.size, name.text);
        return;
    }
    if (fn->exported)
    {
        compiler_error(c, type, "duplicate export %.*s", (int)name.size, name.text);
        return;
    }
    if (!read_prototype(c, c->implemented, type, name, 1, &declared))
    {
        return;
    }
    if (fn->prototype.count != declared.count || fn->prototype.result != declared.result ||
        fn->prototype.variadic != declared.variadic ||
        memcmp(fn->prototype.formals, declared.formals, declared.count * sizeof(declared.formals[0])))
    {
        compiler_error(c, type, "definition of %.*s does not match the module interface", (int)name.size, name.text);
        return;
    }
    fn->exported = 1;
    fn->prototype.signature = declared.signature;
}


/* EN: Export precisely the callable interface, rejecting globals and other unsupported ABI shapes.
 * RU: Экспортировать функции интерфейса, проверив неподдержанные формы ABI. */
static void collect_exports(Compiler *c)
{
    Site top;
    for (top = child(c->implemented->members); top.node.kind && !c->error[0]; top = next(top))
    {
        Site decl = declaration(top);
        Site type = find_child(decl, "Type");
        Token first = first_token(decl);
        Cursor names;
        if (token_is(first, "con") || token_is(first, "adt"))
        {
            continue;
        }
        if (!token_is(first_token(type), "fn"))
        {
            compiler_error(c, top, "unsupported declaration in the implemented module interface");
            return;
        }
        export_function(c, type, first_token(top));
        names = cursor(find_child(top, "NamedTop"));
        while (token_is(read_token(&names), ","))
        {
            export_function(c, type, read_token(&names));
        }
    }
}


/* EN: Compile a single implement declaration and its included interface definitions.
 * RU: Подготовить одну реализацию implement и подключённые объявления интерфейсов. */
int declare_module(Compiler *c)
{
    Site root = root_site(c->sources[0].tree);
    Site implements = child(root);
    Token name = first_token(child(implements));
    if (!is_site(implements, "Names") || next(child(implements)).node.kind || !token_name(name))
    {
        compiler_error(c, root, "expected exactly one implemented module");
        return 0;
    }
    collect(c, 0);
    if (c->error[0])
    {
        return 0;
    }
    c->implemented = find_module(c, name);
    if (!c->implemented)
    {
        compiler_error(c, implements, "missing interface for the implemented module");
        return 0;
    }
    declare_globals(c);
    {
        unsigned index;
        for (index = 0; index < c->source_count && !c->error[0]; index++)
        {
            Site top = child(root_site(c->sources[index].tree));
            add_functions(c, top);
        }
    }
    collect_exports(c);
    if (!c->function_count)
    {
        compiler_error(c, root, "module has no function definitions");
    }
    return !c->error[0];
}


/* EN: Look up a callable import and allocate its ordinal on first use.
 * RU: Разрешить импортируемый вызов и назначить ему номер при первом использовании. */
Import *import_function(Compiler *c, Module *module, Token name, Site site)
{
    unsigned index;
    unsigned ordinal;
    Site member;
    Import *import;
    for (index = 0; index < c->import_count; index++)
    {
        import = &c->imports[index];
        if (import->owner == module && token_equal(import->prototype.name, name))
        {
            return import;
        }
    }
    member = find_member(module, name, &ordinal);
    if (!token_is(first_token(find_child(member, "Type")), "fn"))
    {
        compiler_error(c, site, "unknown function %.*s in %.*s", (int)name.size, name.text,
            (int)module->name.size, module->name.text);
        return NULL;
    }
    if (c->import_count == IMPORT_LIMIT)
    {
        compiler_error(c, site, "too many callable imports");
        return NULL;
    }
    import = &c->imports[c->import_count];
    if (!read_prototype(c, module, find_child(member, "Type"), name, 1, &import->prototype))
    {
        return NULL;
    }
    if (module->import_index < 0)
    {
        module->import_index = (int)c->load_count++;
    }
    import->owner = module;
    import->index = module->imports++;
    c->import_count++;
    return import;
}
