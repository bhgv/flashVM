/* Copyright (c) 2026 bhgv
 * EN: Lower the hosted Styxnamed Table's selectors and typed access to checked ADT calls.
 * RU: Понижать селекторы и типизированный доступ Styxnamed Table в проверяемые вызовы ADT.
 */


/* EN: Locate a checked, borrowed ADT type that belongs to Styxnamed.
 * RU: Найти проверенный заимствованный тип ADT модуля Styxnamed. */
static Type *styxnamedadt(Type *type)
{
    if (!type || type->kind != Tref || type->tof->kind != Tadt)
    {
        return nil;
    }
    Type *adt = type->tof;
    if (!adt->decl || !adt->decl->dot || !adt->decl->sym || !adt->decl->dot->sym ||
        strcmp(adt->decl->dot->sym->name, "Styxnamed"))
    {
        return nil;
    }
    return adt;
}


/* EN: Recognize only the opted-in Table type.
 * RU: Распознать только поддерживаемый тип Table. */
static Type *styxtable(Type *type)
{
    Type *adt = styxnamedadt(type);
    return adt && !strcmp(adt->decl->sym->name, "Table") ? adt : nil;
}


/* EN: Recognize only the two read-only byte-indexing views.
 * RU: Распознать два представления для чтения байтов по индексу. */
static int styxrecordview(Type *type)
{
    Type *adt = styxnamedadt(type);
    return adt && (!strcmp(adt->decl->sym->name, "SRecord") ||
        !strcmp(adt->decl->sym->name, "SRecordData"));
}


/* EN: Fill the omitted receive mode for the exact hosted Styxnamed RecordPort method.
 * RU: Подставить опущенный режим приёма для точного метода RecordPort модуля Styxnamed. */
static void styxrecvdefault(Node *call)
{
    Node *method = call->left;
    if (call->right)
    {
        return;
    }
    if (method->op == Omdot)
    {
        method = method->right;
    }
    if (method->op != Odot || !method->right->decl || !method->right->decl->sym ||
        strcmp(method->right->decl->sym->name, "recv"))
    {
        return;
    }
    Type *adt = styxnamedadt(method->left->ty);
    if (!adt || strcmp(adt->decl->sym->name, "RecordPort"))
    {
        return;
    }
    call->right = mkunary(Oseq, mkconst(&call->src, -1));
}


/* EN: Locate name on a checked Styxnamed receiver; borrow the declaration.
 * RU: Найти name на проверенном получателе Styxnamed. Объявление заимствуется. */
static Decl *styxmethod(Node *receiver, char *name)
{
    Type *adt = styxnamedadt(receiver->ty);
    return adt ? namedot(adt->ids, enter(name, 0)) : nil;
}


/* EN: Rewrite target in place as one checked self call. receiver and optional
 * argument already have checked types. Preserve normal imported-module dispatch.
 * RU: Переписать target в проверенный вызов с self. receiver и необязательный
 * argument уже типизированы. Сохранить обычную диспетчеризацию импорта модуля. */
static Ok styxcall(Node *target, Node *receiver, char *name, Node *argument)
{
    Ok result = {0, 0};
    Decl *method = styxmethod(receiver, name);
    Type *adt = styxnamedadt(receiver->ty);
    if (!method || method->store != Dfn || !adt)
    {
        nerror(target, "Styxnamed receiver lacks method %s", name);
        target->ty = terror;
        return result;
    }
    method->ty = usetype(validtype(method->ty, adt->decl));
    if (method->ty->kind != Tfn || !method->ty->ids || !method->ty->ids->implicit ||
        method->ty->polys || method->ty->varargs)
    {
        nerror(target, "invalid Styxnamed receiver method %s", name);
        target->ty = terror;
        return result;
    }
    Decl *owner = adt->decl;
    while (owner && owner->link)
    {
        owner = owner->link;
    }
    Node *module = owner && owner->timport ? owner->timport->eimport : nil;
    if ((module && (module->ty->kind != Tmodule || valistype(module))) ||
        (!module && method->dot && method->dot->dot && !isimpmod(method->dot->dot->sym)))
    {
        nerror(target, "import the ADT from a loaded Styxnamed module before using its indexing or selectors");
        target->ty = terror;
        return result;
    }
    Node *member = mkdeclname(&target->src, method);
    member->left = module;
    Node *fn = mkbin(Odot, receiver, member);
    fn->ty = method->ty;
    Node *arguments = argument ? mkunary(Oseq, argument) : nil;
    target->op = Ocall;
    target->left = fn;
    target->right = passimplicit(fn, arguments);
    target->ty = fn->ty->tof;
    target->decl = nil;
    increfs(method);
    usedty(fn->ty);
    if (module)
    {
        modrefable(fn->ty);
    }
    result.ok = result.allok = argcompat(target, fn->ty->ids, target->right);
    return result;
}


/* EN: Recognize a selector call created while checking the left side.
 * RU: Распознать вызов селектора, созданный при проверке левой части. */
static int styxselector(Node *value)
{
    if (value->op != Ocall || !styxtable(value->ty) || value->left->op != Odot)
    {
        return 0;
    }
    Decl *method = value->left->right->decl;
    return method && (method == styxmethod(value->left->left, "selectname") ||
        method == styxmethod(value->left->left, "selectindex") ||
        method == styxmethod(value->left->left, "selectbig"));
}


/* EN: Choose a typed store for the checked right-hand value, or reject it.
 * RU: Выбрать запись по проверенному типу правой части либо отклонить её. */
static Ok styxstore(Node *target, Node *left, Node *right)
{
    char *name = nil;
    if (right->ty == tint)
    {
        name = "putint";
    }
    else if (right->ty == tbig)
    {
        name = "putbig";
    }
    else if (right->ty == treal)
    {
        name = "putreal";
    }
    else if (right->ty == tstring)
    {
        name = "putstring";
    }
    else if (styxtable(right->ty))
    {
        name = "puttable";
    }
    if (name)
    {
        return styxcall(target, left, name, right);
    }
    Ok result = {0, 0};
    nerror(target, "Styxnamed Table assignment requires int, big, real, string or Table; use putval for a boxed value");
    target->ty = terror;
    return result;
}


/* EN: Select a checked scalar read matching the target type, or return NULL.
 * RU: Выбрать проверенное чтение скаляра требуемого типа либо вернуть NULL. */
static char *styxcast(Type *type)
{
    if (type == tint)
    {
        return "asint";
    }
    if (type == tbig)
    {
        return "asbig";
    }
    if (type == treal)
    {
        return "asreal";
    }
    if (type == tstring)
    {
        return "asstring";
    }
    return nil;
}


/* EN: Convert an already checked Table RHS when an ordinary destination has a
 * supported scalar type. Update the borrowed RHS slot only after validation.
 * RU: Прочитать уже проверенную правую часть Table, если обычная цель имеет
 * поддерживаемый скалярный тип. Обновить слот только после проверки. */
static Ok styxassignread(Node **right, Type *destination)
{
    char *read = styxcast(destination);
    if (!read || !styxtable((*right)->ty))
    {
        Ok ordinary = {1, 1};
        return ordinary;
    }
    Node *source = *right;
    Node *call = mkunary(Ocall, source);
    Ok result = styxcall(call, source, read, nil);
    if (result.allok)
    {
        *right = call;
    }
    return result;
}
