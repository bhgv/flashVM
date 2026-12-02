/* Copyright (c) 2026 bhgv
 * EN: Bind moved script initializers to their original module declarations.
 * RU: Привязка перенесённых инициализаторов к исходным объявлениям модуля.
 */
#include "script_source.h"


/* EN: Lower a borrowed Ovardecli from the script entry in place. Bind the
 * retained varinit assignment chain to the original globals and check the
 * RHS in the current lexical scope. Return zero for an ordinary declaration.
 * RU: Преобразовать заимствованный Ovardecli из точки входа на месте.
 * Связать цепочку varinit с исходными глобальными переменными и проверить
 * правую часть в текущей области видимости. Для обычного объявления вернуть ноль. */
static int script_initializer(Node *node)
{
    Decl *names = node->left->decl;
    if (!limbo_script_initializer(fline(names->src.start.line).file->name))
    {
        return 0;
    }

    Node *assignment = node->right;
    for (Decl *name = names; name; name = name->next)
    {
        Decl *global = name->sym->decl;
        while (global && global->scope > ScopeGlobal)
        {
            global = global->old;
        }
        if (!global || global->store != Dglobal)
        {
            error(name->src.start, "missing script variable %s", name->sym->name);
            return 1;
        }
        global->refs = declrefsum(global->refs, 1);
        assignment->left->decl = global;
        assignment = assignment->right;
    }
    *node = *node->right;
    echeck(node, 0, 0, nil);
    return 1;
}
