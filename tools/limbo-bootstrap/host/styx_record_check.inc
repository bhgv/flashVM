/* Copyright (c) 2026 bhgv
 * EN: Derive a complete named Styxfield projection from a checked native ADT.
 * RU: Выводить полную именованную проекцию Styxfield из проверенного нативного ADT.
 */
#define STYX_RECORD_FIELDS 64 /* Structured message leaf count shared by host and adapter. */


/* EN: Match the real module access rather than reserving an unqualified function name.
 * RU: Сопоставить обращение к модулю, не резервируя неквалифицированное имя функции. */
static int styxrecordmethod(const Node *callee)
{
    return callee->op == Omdot && callee->left->ty->kind == Tmodule &&
        callee->left->ty->decl && callee->left->ty->decl->sym &&
        !strcmp(callee->left->ty->decl->sym->name, "Styxfield") &&
        callee->right->op == Oname && callee->right->decl && callee->right->decl->sym &&
        !strcmp(callee->right->decl->sym->name, "publishrecord");
}


/* EN: Build one named accessor entry for a previously checked scalar field.
 * RU: Собрать одну именованную запись аксессора проверенного скалярного поля. */
static Node *styxrecordentry(Src *src, Type *owner, Decl *field)
{
    Node *selection = styxfieldselect(src, enter(".record_owner", 0), field->sym, 0);
    selection->ty = field->ty;
    selection->right->decl = field;
    Decl *access = styxfieldaccessor(src, owner, selection);
    if (!access)
    {
        return nil;
    }
    Node *method = mkdeclname(src, access);
    int length = strlen(field->sym->name);
    char *name = allocmem(length + 1);
    memcpy(name, field->sym->name, length + 1);
    Node *key = mksconst(src, enterstring(name, length));
    return mkunary(Otuple, mkbin(Oseq, key, mkunary(Oseq, method)));
}


/* EN: Plan supported owner fields before generating any callback or changing the call.
 * RU: Выбрать поддерживаемые поля до создания функций и изменения вызова. */
static int styxrecordfields(Node *owner, Decl *fields[STYX_RECORD_FIELDS])
{
    Type *type = owner->ty;
    if (type->kind != Tref || type->tof->kind != Tadt || type->tof->tags || type->tof->polys)
    {
        nerror(owner, "Styxfield.publishrecord requires a ref to an ordinary native ADT");
        return 0;
    }
    int count = 0;
    for (Decl *field = type->tof->ids; field; field = field->next)
    {
        if (field->store != Dfield)
        {
            continue;
        }
        if (count == STYX_RECORD_FIELDS ||
            (field->ty != tint && field->ty != tbig && field->ty != tstring))
        {
            nerror(owner, "Styxfield.publishrecord requires at most 64 int, big or string fields");
            return 0;
        }
        fields[count++] = field;
    }
    if (!count)
    {
        nerror(owner, "Styxfield.publishrecord requires at least one scalar field");
    }
    return count;
}


/* EN: Extend a three-operand publishrecord call with its checked accessor lists.
 * The visible owner expression stays in place and is evaluated once.
 * RU: Дополнить трёхаргументный publishrecord проверенными списками аксессоров.
 * Выражение владельца остаётся на месте и вычисляется один раз. */
static Ok styxrecordargs(Node *call, int global)
{
    Ok unchanged = {1, 1};
    Node *args = call->right;
    if (global || !styxrecordmethod(call->left) || !args || !args->right ||
        !args->right->right || args->right->right->right)
    {
        return unchanged;
    }
    Node *last = args->right->right;
    Node *owner = last->left;
    Decl *fields[STYX_RECORD_FIELDS];
    int count = styxrecordfields(owner, fields);
    Ok refused = {0, 0};
    if (!count)
    {
        return refused;
    }
    Src *src = &call->src;
    Node *lists[3];
    for (int i = 0; i < 3; ++i)
    {
        lists[i] = mkname(src, enter("nil", 0));
    }
    for (int i = count - 1; i >= 0; --i)
    {
        Decl *field = fields[i];
        int slot = field->ty == tint ? 0 : field->ty == tbig ? 1 : 2;
        Node *entry = styxrecordentry(src, owner->ty, field);
        if (!entry)
        {
            return refused;
        }
        lists[slot] = mkbin(Ocons, entry, lists[slot]);
    }
    Node *tail = mkbin(Oseq, lists[0], mkbin(Oseq, lists[1], mkunary(Oseq, lists[2])));
    Ok checked = echeck(tail, 0, global, nil);
    if (checked.allok)
    {
        last->right = tail;
    }
    return checked;
}
