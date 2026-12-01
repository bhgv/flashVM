/* Copyright (c) 2026 bhgv
 * EN: Bind private module storage and private record names across source fragments.
 * RU: Связывание внутренней памяти модуля и имён ADT из исходных фрагментов. */
#include "internal.h"


/* EN: Return the existing MP slot for a private variable, if any.
 * RU: Вернуть ячейку MP внутренней переменной, если она существует. */
static Value global(Compiler *c, Token name)
{
    unsigned index;
    for (index = 0; index < c->global_count; index++)
    {
        if (token_equal(c->globals[index].name, name))
        {
            return c->globals[index].value;
        }
    }
    return (Value){0};
}


/* EN: Resolve storage in lexical order, preferring the innermost local.
 * RU: Разрешить имя ячейки, отдавая приоритет ближайшей локальной переменной. */
Value variable(Compiler *c, Token name)
{
    Local *local = find_local(c, name);
    return local ? (local->value.mode == ABSENT ? (Value){0} : local->value) : global(c, name);
}


/* EN: Reserve a default-initialized global at a cell boundary and save its type map.
 * RU: Выделить глобальной переменной ячейки с начальным значением и сохранить её тип. */
static void add_global(Compiler *c, Token name, Site site, const Type *type)
{
    unsigned cells = (type->size + CELL - 1) / CELL;
    Value slot = {type, MP, (int)(c->data_count * CELL), 0};
    if (!type->size || type->kind == T_VARIANT || global(c, name).type || find_module(c, name) || c->global_count == LOCAL_LIMIT ||
        cells > DATA_LIMIT - c->data_count)
    {
        compiler_error(c, site, "duplicate global name or exhausted module storage");
        return;
    }
    c->globals[c->global_count++] = (Local){name, site, slot, 0, 1};
    c->data_count += cells;
}


/* EN: Resolve typed file-scope variables before laying out any function bodies.
 * RU: Разрешить типы переменных уровня файла перед трансляцией тел функций. */
void declare_globals(Compiler *c)
{
    unsigned index;
    for (index = 0; index < c->source_count && !c->error[0]; index++)
    {
        Site top;
        for (top = child(root_site(c->sources[index].tree)); top.node.kind && !c->error[0]; top = next(top))
        {
            Site decl = declaration(top);
            Site type = find_child(decl, "Type");
            if (type.node.kind && !token_is(first_token(decl), "type"))
            {
                const Type *layout;
                Cursor names = cursor(find_child(top, "NamedTop"));
                Token key = first_token(top);
                if (first_token(decl).text != first_token(type).text || next(type).node.kind)
                {
                    compiler_error(c, decl, "unsupported global initializer or qualifier");
                    return;
                }
                layout = read_type(c, c->implemented, type);
                if (!layout)
                {
                    return;
                }
                do
                {
                    add_global(c, key, top, layout);
                    if (!token_is(read_token(&names), ","))
                    {
                        break;
                    }
                    key = read_token(&names);
                } while (!c->error[0]);
            }
        }
    }
}
