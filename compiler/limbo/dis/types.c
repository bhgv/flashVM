/* Copyright (c) 2026 bhgv
 * EN: Resolve supported types, native layouts and existing Dis signatures.
 * RU: Разрешение поддержанных типов, нативная раскладка и сигнатуры Dis. */
#include "internal.h"
#include <string.h>


/* EN: Return the canonical scalar type for kind, or NULL for composites.
 * RU: Вернуть канонический скалярный тип или NULL для составного типа. */
const Type *primitive(TypeKind kind)
{
    static const Type types[] = {
        {.kind = T_VOID, .align = 1},
        {.kind = T_BYTE, .size = 1, .align = 1},
        {.kind = T_INT, .size = CELL, .align = CELL},
        {.kind = T_BIG, .size = CELL, .align = CELL},
        {.kind = T_REAL, .size = CELL, .align = CELL},
        {.kind = T_STRING, .size = CELL, .align = CELL, .pointer = 1},
        {.kind = T_NIL, .size = CELL, .align = CELL, .pointer = 1}
    };
    unsigned index;
    for (index = 0; index < sizeof(types) / sizeof(types[0]); index++)
    {
        if (types[index].kind == kind)
        {
            return &types[index];
        }
    }
    return NULL;
}


/* EN: Round a bounded offset up to its power-of-two native alignment.
 * RU: Округлить смещение вверх до нативного выравнивания. */
unsigned align_to(unsigned offset, unsigned alignment)
{
    return (offset + alignment - 1) & ~(alignment - 1);
}


/* EN: Set map bits for typed cells at offset, recursing through tuple fields.
 * RU: Отметить ссылочные ячейки типа по offset, включая поля кортежа. */
void map_type(unsigned char *map, const Type *type, unsigned offset)
{
    unsigned index;
    if (type->pointer)
    {
        unsigned cell = offset / CELL;
        map[cell / 8] |= (unsigned char)(0x80U >> (cell % 8));
    }
    for (index = 0; index < type->count; index++)
    {
        map_type(map, type->fields[index], offset + type->offsets[index]);
    }
}


/* EN: Append a derived type to c's bounded storage, returning its stable address.
 * RU: Добавить составной тип в хранилище c и вернуть его устойчивый адрес. */
Type *new_type(Compiler *c, Site site, TypeKind kind)
{
    Type *type;
    if (c->type_count == TYPE_LIMIT)
    {
        compiler_error(c, site, "too many derived types");
        return NULL;
    }
    type = &c->types[c->type_count++];
    type->kind = kind;
    return type;
}


/* EN: Intern an array or channel type with a single traced owner cell.
 * RU: Найти или добавить тип массива или канала с одной ссылочной ячейкой. */
const Type *container_type(Compiler *c, TypeKind kind, const Type *element, Site site)
{
    unsigned index;
    Type *type;
    if (!element || !element->size || element->kind == T_VOID || element->kind == T_VARIANT || element->kind == T_NIL || element->kind == T_MODULE)
    {
        compiler_error(c, site, "unsupported array or channel element type");
        return NULL;
    }
    for (index = 0; index < c->type_count; index++)
    {
        type = &c->types[index];
        if (type->kind == kind && type->element == element)
        {
            return type;
        }
    }
    type = new_type(c, site, kind);
    if (type)
    {
        type->size = CELL;
        type->align = CELL;
        type->pointer = 1;
        type->element = element;
    }
    return type;
}


/* EN: Append one named or anonymous field with natural NC64 alignment.
 * RU: Добавить именованное или анонимное поле с нативным выравниванием NC64. */
int add_field(Compiler *c, Type *type, const Type *field_type, Token name, Site site)
{
    unsigned index = type->count;
    unsigned offset;
    if (!field_type || !field_type->size || field_type->kind == T_VARIANT || field_type->kind == T_NIL || index == RECORD_LIMIT)
    {
        compiler_error(c, site, "unsupported record field type or arity");
        return 0;
    }
    offset = align_to(type->size, field_type->align);
    if (offset > FRAME_LIMIT || field_type->size > FRAME_LIMIT - offset)
    {
        compiler_error(c, site, "record layout is too large");
        return 0;
    }
    type->fields[index] = field_type;
    type->field_names[index] = name;
    type->offsets[index] = offset;
    type->count++;
    type->size = offset + field_type->size;
    if (type->align < field_type->align)
    {
        type->align = field_type->align;
    }
    return 1;
}


/* EN: Intern the native layout for a tuple of borrowed fields in source order.
 * RU: Найти или разметить кортеж со списком заимствованных типов полей. */
const Type *tuple_type(Compiler *c, const Type *const *fields, unsigned count, Site site)
{
    unsigned index;
    Type *type;
    if (count < 2 || count > FORMAL_LIMIT)
    {
        compiler_error(c, site, "invalid tuple arity");
        return NULL;
    }
    for (index = 0; index < count; index++)
    {
        if (!fields[index] || !fields[index]->size || fields[index]->kind == T_VARIANT || fields[index]->kind == T_NIL)
        {
            compiler_error(c, site, "unsupported tuple field type");
            return NULL;
        }
    }
    for (index = 0; index < c->type_count; index++)
    {
        type = &c->types[index];
        if (type->kind == T_TUPLE && type->count == count &&
            !memcmp(type->fields, fields, count * sizeof(*fields)))
        {
            return type;
        }
    }
    type = new_type(c, site, T_TUPLE);
    if (type)
    {
        type->align = 1;
        for (index = 0; index < count; index++)
        {
            if (!add_field(c, type, fields[index], (Token){0}, site))
            {
                return NULL;
            }
        }
        type->size = align_to(type->size, type->align);
    }
    return type;
}


/* EN: Resolve a declared module to its nominal, single-cell instance type.
 * RU: Получить номинальный ссылочный тип экземпляра указанного модуля. */
const Type *module_type(Compiler *c, Module *module, Site site)
{
    Type *type;
    if (module->type)
    {
        return module->type;
    }
    type = new_type(c, site, T_MODULE);
    if (type)
    {
        type->size = CELL;
        type->align = CELL;
        type->pointer = 1;
        type->module = module;
        module->type = type;
    }
    return type;
}


/* EN: Match one scalar keyword, returning NULL for every other token.
 * RU: Разрешить ключевое слово скалярного типа. */
const Type *scalar_type(Token token)
{
    if (token_is(token, "int"))
    {
        return primitive(T_INT);
    }
    if (token_is(token, "byte"))
    {
        return primitive(T_BYTE);
    }
    if (token_is(token, "big"))
    {
        return primitive(T_BIG);
    }
    if (token_is(token, "real"))
    {
        return primitive(T_REAL);
    }
    if (token_is(token, "string"))
    {
        return primitive(T_STRING);
    }
    return NULL;
}


/* EN: Intern a single managed reference cell to a declared ADT layout.
 * RU: Найти или добавить тип ссылочной ячейки для объявленного ADT. */
const Type *reference_type(Compiler *c, const Type *target, Site site)
{
    unsigned index;
    Type *type;
    if (!target || (target->kind != T_ADT && target->kind != T_VARIANT))
    {
        compiler_error(c, site, "ref requires a supported named ADT");
        return NULL;
    }
    for (index = 0; index < c->type_count; index++)
    {
        type = &c->types[index];
        if (type->kind == T_REF && type->element == target)
        {
            return type;
        }
    }
    type = new_type(c, site, T_REF);
    if (type)
    {
        type->size = CELL;
        type->align = CELL;
        type->pointer = 1;
        type->element = target;
    }
    return type;
}


/* EN: Resolve one grammar Type node in the supported signature profile.
 * RU: Разрешить узел Type в поддерживаемых сигнатурах. */
const Type *read_type(Compiler *c, Module *owner, Site site)
{
    Token token = first_token(site);
    const Type *builtin = scalar_type(token);
    if (!site.node.kind)
    {
        return primitive(T_VOID);
    }
    if (builtin)
    {
        return builtin;
    }
    if (token_is(token, "array"))
    {
        return container_type(c, T_ARRAY, read_type(c, owner, find_child(site, "Type")), site);
    }
    if (token_is(token, "chan") || token_is(token, "list"))
    {
        return container_type(c, token_is(token, "chan") ? T_CHAN : T_LIST,
            read_type(c, owner, find_child(site, "Type")), site);
    }
    if (token_is(token, "("))
    {
        Site item;
        unsigned count = 0;
        const Type *fields[FORMAL_LIMIT];
        for (item = child(find_child(site, "TypeList")); item.node.kind; item = next(item))
        {
            if (count == FORMAL_LIMIT)
            {
                compiler_error(c, item, "too many tuple fields");
                return NULL;
            }
            fields[count++] = read_type(c, owner, item);
        }
        return tuple_type(c, fields, count, site);
    }
    if (token_is(token, "ref"))
    {
        return reference_type(c, read_type(c, owner, find_child(site, "Type")), site);
    }
    if (find_child(site, "NamedType").node.kind)
    {
        return named_type(c, owner, find_child(site, "NamedType"));
    }
    compiler_error(c, site, "unsupported type: %.*s", (int)token.size, token.text);
    return NULL;
}


/* EN: Resolve one grouped formal and append its names and ABI offsets to fn.
 * RU: Разрешить общий тип параметров и добавить их имена и смещения в fn. */
static int read_formal(Compiler *c, Module *owner, Prototype *fn, Site formal)
{
    const Type *type;
    Site name;
    if (token_is(first_token(formal), "*"))
    {
        fn->variadic = 1;
        return 1;
    }
    name = child(find_child(formal, "Names"));
    if (!name.node.kind || !find_child(formal, "Type").node.kind)
    {
        compiler_error(c, formal, "unsupported formal parameter");
        return 0;
    }
    type = read_type(c, owner, find_child(formal, "Type"));
    if (!type || !type->size)
    {
        compiler_error(c, formal, "parameter requires a complete value layout");
        return 0;
    }
    for (; name.node.kind; name = next(name))
    {
        if (fn->count == FORMAL_LIMIT)
        {
            compiler_error(c, name, "too many formal parameters");
            return 0;
        }
        fn->extent = align_to(fn->extent, type->align);
        if (fn->extent > FRAME_LIMIT || type->size > FRAME_LIMIT - fn->extent)
        {
            compiler_error(c, name, "formal parameter extent exceeds the native frame limit");
            return 0;
        }
        fn->offsets[fn->count] = fn->extent;
        fn->formals[fn->count] = type;
        fn->names[fn->count++] = name;
        fn->extent += type->size;
    }
    return 1;
}


/* EN: Read parameters and result from a function declaration or definition.
 * RU: Прочитать параметры и результат объявления или определения функции. */
int read_prototype(Compiler *c, Module *owner, Site site, Token name, int linkage, Prototype *out)
{
    Site formal;
    Prototype fn = {0};
    Site params = find_child(site, "Parameters");
    if (!params.node.kind || first_token(find_child(site, "PolyParameters")).size ||
        first_token(find_child(site, "ForPoly")).size || first_token(find_child(site, "Raises")).size)
    {
        compiler_error(c, site, "expected a function without polymorphic parameters or declared exceptions");
        return 0;
    }
    fn.name = name;
    fn.extent = ARGUMENT_START;
    fn.result = read_type(c, owner, find_child(site, "Type"));
    if (!fn.result || (!fn.result->size && fn.result->kind != T_VOID))
    {
        compiler_error(c, site, "result requires a complete value layout");
        return 0;
    }
    for (formal = child(params); formal.node.kind; formal = next(formal))
    {
        if (!read_formal(c, owner, &fn, formal))
        {
            return 0;
        }
    }
    if (linkage && !sign_function(c, site, &fn))
    {
        return 0;
    }
    *out = fn;
    return 1;
}
