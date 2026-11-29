/* Copyright (c) 2026 bhgv
 * EN: Derive named live projection accessors from checked native ADT paths.
 * RU: Выводить аксессоры живой проекции из проверенных путей нативного ADT.
 */
#define STYX_RECORD_FIELDS 64 /* Maximum number of statically described leaf paths. */
#define STYX_RECORD_DEPTH 8 /* Maximum number of named components in a path. */
#define STYX_RECORD_PATH 63 /* Maximum bytes in the dotted export suffix. */
#define STYX_RECORD_KINDS 6 /* Three scalar kinds and an array loader for each. */

typedef struct StyxRecordPath
{
    Decl *members[STYX_RECORD_DEPTH]; /* Resolved fields from the root to the leaf. */
    char name[STYX_RECORD_PATH + 1]; /* Dotted path, also used as part of the export name. */
    int depth; /* Number of initialized members. */
    int slot; /* Scalar or array accessor list in the runtime ABI. */
} StyxRecordPath;


/* EN: Recognize the checked module-qualified publication call.
 * RU: Распознать проверенный вызов публикации через имя модуля. */
static int styxrecordmethod(const Node *callee)
{
    if (callee->op != Omdot || callee->left->ty->kind != Tmodule ||
        !callee->left->ty->decl || !callee->left->ty->decl->sym ||
        strcmp(callee->left->ty->decl->sym->name, "Styxfield") ||
        callee->right->op != Oname || !callee->right->decl || !callee->right->decl->sym)
    {
        return 0;
    }
    const char *name = callee->right->decl->sym->name;
    return !strcmp(name, "publishrecords") ? 2 : !strcmp(name, "publishrecord");
}


/* EN: Classify one supported scalar or scalar array. Return -1 for a container or unsupported type.
 * RU: Определить вид скаляра или массива скаляров. Для контейнера или иного типа вернуть -1. */
static int styxrecordkind(Type *type)
{
    int array = type->kind == Tarray;
    Type *element = array ? type->tof : type;
    int slot = element == tint ? 0 : element == tbig ? 1 : element == tstring ? 2 : -1;
    return slot < 0 ? -1 : slot + 3*array;
}


/* EN: Enumerate fields in place. Reject cyclic, tagged and unrepresentable structures before emitting code.
 * RU: Обойти поля. Отклонить циклическую, вариантную или непредставимую структуру до генерации. */
static int styxrecordfields(Type *type, Type **ancestors, StyxRecordPath path,
    StyxRecordPath *leaves, int *count)
{
    if (type->kind == Tref)
    {
        type = type->tof;
    }
    if (type->kind != Tadt || type->tags || type->polys || path.depth == STYX_RECORD_DEPTH)
    {
        return 0;
    }
    for (int i = 0; i < path.depth; ++i)
    {
        if (ancestors[i] == type)
        {
            return 0;
        }
    }
    ancestors[path.depth] = type;
    int first = *count;
    size_t prefix = strlen(path.name);
    for (Decl *field = type->ids; field; field = field->next)
    {
        if (field->store != Dfield)
        {
            continue;
        }
        const char *name = field->sym->name;
        size_t size = strlen(name);
        if (!size || prefix + (prefix != 0) + size > STYX_RECORD_PATH ||
            !strcmp(name, "__proto__") || !strcmp(name, "__constructor__"))
        {
            return 0;
        }
        StyxRecordPath child = path;
        if (prefix)
        {
            child.name[prefix] = '.';
        }
        memcpy(child.name + prefix + (prefix != 0), name, size + 1);
        child.members[child.depth++] = field;
        child.slot = styxrecordkind(field->ty);
        if (child.slot < 0)
        {
            if (!styxrecordfields(field->ty, ancestors, child, leaves, count))
            {
                return 0;
            }
        }
        else
        {
            if (*count == STYX_RECORD_FIELDS)
            {
                return 0;
            }
            leaves[(*count)++] = child;
        }
    }
    return first < *count;
}


/* EN: Build an ordinary member read on an already checked prefix.
 * RU: Построить обычное обращение к полю проверенного префикса. */
static Node *styxrecordselect(Src *src, Sym *owner, const StyxRecordPath *path, int first, int end)
{
    Node *node = mkname(src, owner);
    for (int i = first; i < end; ++i)
    {
        node = mkbin(Odot, node, mkname(src, path->members[i]->sym));
    }
    return node;
}


/* EN: Capture each reference edge once per operation, then check it before descent.
 * RU: Захватить каждый переход по ссылке один раз за операцию и проверить перед спуском. */
static Node *styxrecordbody(Src *src, Sym *owner, const StyxRecordPath *path, int first,
    Decl *operation, Decl *value)
{
    for (int i = first; i < path->depth - 1; ++i)
    {
        if (path->members[i]->ty->kind == Tref)
        {
            char name[24];
            snprint(name, sizeof name, ".record.%d", i);
            Sym *saved = enter(name, 0);
            Node *read = styxrecordselect(src, owner, path, first, i + 1);
            Node *capture = mkbin(Odas, mkname(src, saved), read);
            Node *missing = mkbin(Oeq, mkname(src, saved), mkname(src, enter("nil", 0)));
            Node *fallback = mkname(src, value ? value->sym : enter("nil", 0));
            Node *refusal = mkbin(Oif, missing, mkunary(Oseq, styxfieldreturn(src, 0, fallback)));
            Node *rest = styxrecordbody(src, saved, path, i + 1, operation, value);
            return mkbin(Oseq, capture, mkbin(Oseq, refusal, rest));
        }
    }
    Node *read = styxrecordselect(src, owner, path, first, path->depth);
    Node *reply = styxfieldreturn(src, 1, read);
    if (!operation)
    {
        return reply;
    }
    Node *writing = mkbin(Oeq, mkname(src, operation->sym), mkconst(src, 1));
    Node *target = styxrecordselect(src, owner, path, first, path->depth);
    Node *write = mkbin(Oas, target, mkname(src, value->sym));
    return mkbin(Oseq, mkbin(Oif, writing, mkunary(Oseq, write)), reply);
}


/* EN: Register a private typed getter or setter against the retained root.
 * RU: Зарегистрировать закрытый типизированный аксессор для удерживаемого корня. */
static Decl *styxrecordaccess(Src *src, Type *owner, const StyxRecordPath *path)
{
    char name[64];
    snprint(name, sizeof name, ".styxrecord.%d", nfns);
    Type *leaf = path->members[path->depth - 1]->ty;
    Decl *instance = styxfieldarg(src, "owner", owner);
    Decl *operation = nil;
    Decl *value = nil;
    if (path->slot < 3)
    {
        operation = styxfieldarg(src, "operation", tint);
        value = styxfieldarg(src, "value", leaf);
        instance->next = operation;
        operation->next = value;
    }
    Decl *accepted = mkdecl(src, Dfield, tint);
    accepted->next = mkdecl(src, Dfield, leaf);
    Type *tuple = mktype(&src->start, &src->stop, Ttuple, nil, accepted);
    Type *type = usetype(validtype(mktype(&src->start, &src->stop, Tfn, tuple, instance), nil));
    Decl *accessor = styxfieldarg(src, name, type);
    accessor->store = Dfn;
    accessor->scope = ScopeGlobal;
    Node *body = styxrecordbody(src, instance->sym, path, 0, operation, value);
    Node *function = fndecl(mkdeclname(src, accessor), type, body);
    if (!fnchk(function))
    {
        return nil;
    }
    fns = reallocmem(fns, ((ulong)nfns + 1) * sizeof *fns);
    fns[nfns++] = accessor;
    return accessor;
}


/* EN: Pass checked named accessors while preserving single evaluation of the source owner.
 * RU: Передать проверенные именованные аксессоры и вычислить владельца один раз. */
static Ok styxrecordargs(Node *call, int global)
{
    Ok unchanged = {1, 1};
    Node *args = call->right;
    int method = global ? 0 : styxrecordmethod(call->left);
    if (!method || !args || !args->right ||
        !args->right->right || args->right->right->right)
    {
        return unchanged;
    }
    Node *last = args->right->right;
    Node *owner = last->left;
    StyxRecordPath leaves[STYX_RECORD_FIELDS];
    StyxRecordPath root = {0};
    Type *ancestors[STYX_RECORD_DEPTH];
    int count = 0;
    Ok refused = {0, 0};
    Type *row = owner->ty;
    if (method == 2 && row->kind == Tarray)
    {
        row = row->tof;
    }
    if ((method == 2 && owner->ty->kind != Tarray) || row->kind != Tref ||
        !styxrecordfields(row, ancestors, root, leaves, &count))
    {
        nerror(owner, "Styxfield projection requires a ref ADT or an array of ref ADT with acyclic scalar fields");
        return refused;
    }
    Src *src = &call->src;
    Node *lists[STYX_RECORD_KINDS];
    for (int i = 0; i < STYX_RECORD_KINDS; ++i)
    {
        lists[i] = mkname(src, enter("nil", 0));
    }
    for (int i = count - 1; i >= 0; --i)
    {
        StyxRecordPath *path = leaves + i;
        Decl *access = styxrecordaccess(src, row, path);
        if (!access)
        {
            return refused;
        }
        int length = strlen(path->name);
        char *name = allocmem(length + 1);
        memcpy(name, path->name, length + 1);
        Node *key = mksconst(src, enterstring(name, length));
        Node *method = mkdeclname(src, access);
        Node *entry = mkunary(Otuple, mkbin(Oseq, key, mkunary(Oseq, method)));
        lists[path->slot] = mkbin(Ocons, entry, lists[path->slot]);
    }
    Node *tail = nil;
    for (int i = STYX_RECORD_KINDS - 1; i >= 0; --i)
    {
        tail = tail ? mkbin(Oseq, lists[i], tail) : mkunary(Oseq, lists[i]);
    }
    Ok checked = echeck(tail, 0, global, nil);
    if (checked.allok)
    {
        last->right = tail;
    }
    return checked;
}
