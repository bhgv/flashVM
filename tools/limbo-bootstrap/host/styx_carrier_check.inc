/* Copyright (c) 2026 bhgv
 * EN: Lower send, recv and debug packing to the Styxnamed codec while preserving native channel identity.
 * RU: Понижать send, recv и отладочную упаковку в кодек Styxnamed с сохранением нативного канала.
 */


/* EN: Recognize exactly a byte array or a channel of byte arrays.
 * RU: Распознать массив байтов или канал с такими массивами. */
static int styxbytearray(Type *type)
{
    return type && type->kind == Tarray && type->tof == tbyte;
}


/* EN: Identify the checked Styxnamed interface behind a module value.
 * RU: Найти проверенный интерфейс Styxnamed за значением модуля. */
static int styxnamedmodule(Type *type)
{
    return type && type->kind == Tmodule && type->decl && type->decl->sym &&
        !strcmp(type->decl->sym->name, "Styxnamed");
}


/* EN: Recognize a method call on a native byte carrier, without affecting other selectors.
 * RU: Распознать вызов метода нативного байтового канала, сохраняя другие селекторы. */
static int styxcarrierselector(Node *dot, Node *parent)
{
    Type *type = dot->left->ty;
    if (!parent || parent->op != Ocall || !type || type->kind != Tchan ||
        !styxbytearray(type->tof) || !dot->right->decl || !dot->right->decl->sym)
    {
        return 0;
    }
    const char *name = dot->right->decl->sym->name;
    return !strcmp(name, "send") || !strcmp(name, "recv");
}


/* EN: Resolve the module from the caller's RecordMessage import. Keep the already
 * checked receiver on the callee until the enclosing call inserts it once.
 * RU: Найти модуль по импорту RecordMessage. Сохранить уже проверенный канал
 * у вызываемого узла до его единственной вставки в аргументы. */
static Ok styxcarriercallee(Node *dot, Node *parent, int isglobal)
{
    Decl *imported = enter("RecordMessage", 0)->decl;
    Node *module = imported ? imported->eimport : nil;
    if (!module || !styxnamedmodule(module->ty) || valistype(module))
    {
        Ok bad = {0, 0};
        nerror(dot, "import RecordMessage from a loaded Styxnamed module to use byte channel send or recv");
        dot->ty = terror;
        return bad;
    }
    Node *receiver = dot->left;
    dot->left = mkdeclname(&dot->src, module->decl);
    dot->op = Omdot;
    Ok ok = echeck(dot, 0, isglobal, parent);
    if (ok.allok)
    {
        dot->right->left = receiver;
    }
    return ok;
}


/* EN: Box an already checked value in the exact imported RecordMessage pick.
 * The synthesized expressions use ordinary Limbo constructors.
 * RU: Обернуть уже проверенное значение в точный pick RecordMessage.
 * Синтезированные выражения используют обычные конструкторы Limbo. */
static Ok styxboxmessage(Node **slot, Type *expected)
{
    Node *value = *slot;
    Type *type = value->ty;
    Ok ok = {1, 1};
    if (type != tany && tcompat(expected, type, 0))
    {
        return ok;
    }
    Type *adt = styxnamedadt(type);
    const char *adt_name = adt ? adt->decl->sym->name : "";
    const char *variant = nil;
    if (type == tbyte)
    {
        variant = "Byteval";
    }
    else if (type == tint)
    {
        variant = "Intval";
    }
    else if (type == tbig)
    {
        variant = "Bigval";
    }
    else if (type == treal)
    {
        variant = "Realval";
    }
    else if (type == tstring)
    {
        variant = "Textval";
    }
    else if (type == tany)
    {
        variant = "Nullval";
    }
    else if (!strcmp(adt_name, "SRecord"))
    {
        variant = "Framed";
    }
    else if (!strcmp(adt_name, "SRecordData") || styxbytearray(type))
    {
        variant = "Bytes";
    }
    else if (!strcmp(adt_name, "Table"))
    {
        variant = "Reference";
    }
    else if (!strcmp(adt_name, "Message") ||
        (type->kind == Tref && type->tof->kind == Tadtpick && type->tof->decl &&
         type->tof->decl->dot && type->tof->decl->dot->sym &&
         !strcmp(type->tof->decl->dot->sym->name, "Message")))
    {
        variant = "Typed";
    }
    if (!variant)
    {
        return ok; /* Normal argument checking emits a mismatch for unsupported types. */
    }
    Decl *tag = namedot(expected->tof->tags, enter((char *)variant, 0));
    if (!tag)
    {
        nerror(value, "Styxnamed.RecordMessage is missing its %s variant", variant);
        ok.ok = ok.allok = 0;
        return ok;
    }
    if (type == tany)
    {
        value = mkconst(&value->src, 0);
    }
    if (styxbytearray(type))
    {
        Type *view = tag->ty->tof->ids->next->ty;
        Node *origin = mknil(&value->src);
        origin->ty = view->tof->ids->next->ty;
        Node *fields = mkbin(Oseq, value, mkunary(Oseq, origin));
        Node *body = mkunary(Otuple, fields);
        body->ty = view->tof;
        value = mkunary(Oref, body);
        value->ty = view;
    }
    Node *owner = mkdeclname(&value->src, expected->tof->decl);
    Node *label = mkbin(Odot, owner, mkdeclname(&value->src, tag));
    Node *fields = mkunary(Oseq, value);
    Node *box = mkbin(Ocall, label, fields);
    ok = tagcast(box, label, fields, tag, 1, 1);
    if (ok.allok)
    {
        Node *reference = mkunary(Oref, box);
        reference->ty = usetype(mktype(&box->src.start, &box->src.stop, Tref, box->ty, nil));
        *slot = reference;
    }
    return ok;
}


/* EN: Insert the checked carrier and optional default, then box the value expected
 * by Styxnamed. Other module and ADT calls retain normal Limbo type checking.
 * RU: Вставить проверенный канал и значение флага по умолчанию, затем обернуть
 * аргумент Styxnamed. Остальные вызовы проверяются обычными правилами Limbo. */
static Ok styxmessageargs(Node *call)
{
    Node *callee = call->left;
    Ok ok = {1, 1};
    Decl *member;
    Node *carrier = nil;
    if (callee->op == Omdot && styxnamedmodule(callee->left->ty) && callee->right->op == Oname)
    {
        member = callee->right->decl;
        carrier = callee->right->left;
        callee->right->left = nil;
    }
    else if (callee->op == Odot && styxnamedadt(callee->left->ty) &&
        !strcmp(styxnamedadt(callee->left->ty)->decl->sym->name, "RecordPort"))
    {
        member = callee->right->decl;
    }
    else
    {
        return ok;
    }
    const char *name = member->sym->name;
    int send = !strcmp(name, "send");
    int recv = !strcmp(name, "recv");
    int pack = !strcmp(name, "pack");
    int unpack = !strcmp(name, "unpack");
    if (!send && !recv && !pack && !unpack)
    {
        return ok;
    }
    if (carrier)
    {
        call->right = mkn(Oseq, carrier, call->right);
        call->right->src = carrier->src;
    }
    int native_channel = (send || recv) && callee->op == Omdot;
    Node **value = &call->right;
    Decl *param = callee->ty->ids;
    if (send || recv)
    {
        param = param->next; /* The channel parameter or implicit RecordPort receiver. */
        if (native_channel && *value)
        {
            value = &(*value)->right;
        }
    }
    Node **mode = value;
    if (send || pack || unpack)
    {
        if (!*value)
        {
            return ok;
        }
        ok = styxboxmessage(&(*value)->left, param->ty);
        mode = &(*value)->right;
    }
    if (ok.allok && !unpack && !*mode)
    {
        *mode = mkunary(Oseq, mkconst(&call->src, -1));
    }
    return ok;
}
