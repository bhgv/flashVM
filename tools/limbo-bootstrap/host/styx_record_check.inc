/* Copyright (c) 2026 bhgv
 * EN: Derive named live projection accessors from checked native ADT paths.
 * RU: Выводить аксессоры живой проекции из проверенных путей нативного ADT.
 */
#define STYX_RECORD_FIELDS 64 /* Maximum number of statically described leaf paths. */
#define STYX_RECORD_DEPTH 8 /* Maximum number of named components in a path. */
#define STYX_RECORD_PATH 63 /* Maximum bytes in the dotted export suffix. */
#define STYX_RECORD_CHILD 6 /* Callback for a tagged reference or an array of record references. */
#define STYX_RECORD_KINDS 7 /* Scalar, scalar-array and record-array accessors. */
#define STYX_RECORD_KEYS 32 /* Maximum keys in a structured StyxRPC selector. */

typedef struct StyxRecordPath
{
    Decl *members[STYX_RECORD_DEPTH]; /* Resolved fields from the root to the leaf. */
    char name[STYX_RECORD_PATH + 1]; /* Dotted path, also used as part of the export name. */
    int depth; /* Number of initialized members. */
    int slot; /* Scalar or array accessor list in the runtime ABI. */
    Decl *tag; /* Exact root variant, or nil for fields shared by all cases. */
} StyxRecordPath;

typedef struct StyxRecordPlan
{
    Type *adapter; /* Checked module type of the active Styxfield instance. */
    Type *rows[STYX_RECORD_DEPTH]; /* Types of ancestor array rows on this path. */
    int fields; /* Total number of staged callback paths. */
} StyxRecordPlan;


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
    if (element->kind == Tref && (element->tof->kind == Tadtpick ||
        (element->tof->kind == Tadt && (array || element->tof->tags))))
    {
        return STYX_RECORD_CHILD;
    }
    if (array && element->kind == Tadt && !element->tags)
    {
        return STYX_RECORD_CHILD;
    }
    return slot < 0 ? -1 : slot + 3*array;
}


static int styxrecordfields(Type *type, Type *variant, Type **ancestors, StyxRecordPath path,
    StyxRecordPath *leaves, int *count);


/* EN: Walk one field list in declaration order. Reserve the root discriminator of a pick.
 * RU: Обойти один список полей по порядку объявления. Зарезервировать тег корневого pick. */
static int styxrecordmembers(Decl *fields, Type **ancestors, StyxRecordPath path,
    StyxRecordPath *leaves, int *count)
{
    size_t prefix = strlen(path.name);
    for (Decl *field = fields; field; field = field->next)
    {
        if (field->store != Dfield)
        {
            continue;
        }
        const char *name = field->sym->name;
        size_t size = strlen(name);
        if (!size || prefix + (prefix != 0) + size > STYX_RECORD_PATH ||
            (!prefix && ancestors[0]->tags && !strcmp(name, "tag")) ||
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
            if (!styxrecordfields(field->ty, nil, ancestors, child, leaves, count))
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
    return 1;
}


/* EN: Enumerate common fields and each named root case, rejecting cyclic or unsupported paths.
 * RU: Обойти общие поля и каждый именованный корневой вариант, отклоняя циклы и неподдерживаемые пути. */
static int styxrecordfields(Type *type, Type *variant, Type **ancestors, StyxRecordPath path,
    StyxRecordPath *leaves, int *count)
{
    if (type->kind == Tref)
    {
        type = type->tof;
    }
    if (type->kind != Tadt || type->polys || path.depth == STYX_RECORD_DEPTH ||
        (type->tags && path.depth))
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
    if (!styxrecordmembers(type->ids, ancestors, path, leaves, count))
    {
        return 0;
    }
    for (Decl *tag = type->tags; tag; tag = tag->next)
    {
        if (variant && tag->ty != variant)
        {
            continue;
        }
        path.tag = tag;
        if (!styxrecordmembers(tag->ty->ids, ancestors, path, leaves, count))
        {
            return 0;
        }
    }
    return type->tags || first < *count;
}


/* EN: Build an ordinary member read on an already checked prefix.
 * RU: Построить обычное обращение к полю проверенного префикса. */
static Node *styxrecordselect(Src *src, Sym *owner, Sym *index, const StyxRecordPath *path, int first, int end)
{
    Node *node = mkname(src, owner);
    if (index)
    {
        node = mkbin(Oindex, node, mkname(src, index));
    }
    for (int i = first; i < end; ++i)
    {
        node = mkbin(Odot, node, mkname(src, path->members[i]->sym));
    }
    return node;
}


/* EN: Capture each reference edge once per operation, then check it before descent.
 * RU: Захватить каждый переход по ссылке один раз за операцию и проверить перед спуском. */
static Node *styxrecordbody(Src *src, Sym *owner, Sym *index, const StyxRecordPath *path, int first,
    Decl *operation, Decl *value)
{
    for (int i = first; i < path->depth - 1; ++i)
    {
        if (path->members[i]->ty->kind == Tref)
        {
            char name[24];
            snprint(name, sizeof name, ".record.%d", i);
            Sym *saved = enter(name, 0);
            Node *read = styxrecordselect(src, owner, index, path, first, i + 1);
            Node *capture = mkbin(Odas, mkname(src, saved), read);
            Node *missing = mkbin(Oeq, mkname(src, saved), mkname(src, enter("nil", 0)));
            Node *fallback = mkname(src, value ? value->sym : enter("nil", 0));
            Node *refusal = mkbin(Oif, missing, mkunary(Oseq, styxfieldreturn(src, 0, fallback)));
            Node *rest = styxrecordbody(src, saved, nil, path, i + 1, operation, value);
            return mkbin(Oseq, capture, mkbin(Oseq, refusal, rest));
        }
    }
    Node *read = styxrecordselect(src, owner, index, path, first, path->depth);
    Node *reply = styxfieldreturn(src, 1, read);
    if (!operation)
    {
        return reply;
    }
    Node *writing = mkbin(Oeq, mkname(src, operation->sym), mkconst(src, 1));
    Node *target = styxrecordselect(src, owner, index, path, first, path->depth);
    Node *write = mkbin(Oas, target, mkname(src, value->sym));
    return mkbin(Oseq, mkbin(Oif, writing, mkunary(Oseq, write)), reply);
}


/* EN: Register a private typed callback for the normal Limbo compiler pass.
 * RU: Зарегистрировать закрытый типизированный обработчик для обычной компиляции Limbo. */
static Decl *styxrecordfn(Src *src, Decl *arguments, Type *result, Node *body)
{
    char name[64];
    snprint(name, sizeof name, ".styxrecord.%d", nfns);
    Type *type = usetype(validtype(mktype(&src->start, &src->stop, Tfn, result, arguments), nil));
    Decl *accessor = styxfieldarg(src, name, type);
    accessor->store = Dfn;
    accessor->scope = ScopeGlobal;
    Node *function = fndecl(mkdeclname(src, accessor), type, body);
    if (!fnchk(function))
    {
        return nil;
    }
    fns = reallocmem(fns, ((ulong)nfns + 1) * sizeof *fns);
    fns[nfns++] = accessor;
    return accessor;
}


/* EN: Register a getter or setter, narrowing the owner before touching a variant field.
 * RU: Зарегистрировать аксессор, уточняя тип владельца до доступа к полю варианта. */
static Decl *styxrecordaccess(Src *src, Type *owner, const StyxRecordPath *path)
{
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
    int narrow = path->tag && owner->tof->kind == Tadt;
    Sym *selected = narrow ? enter(".record_picked", 0) : instance->sym;
    Sym *index = nil;
    if (owner->tof->kind == Ttuple)
    {
        selected = enter(".inline_array", 0);
        index = enter(".inline_index", 0);
    }
    Node *body = styxrecordbody(src, selected, index, path, 0, operation, value);
    if (index)
    {
        body = styxfieldbounds(src, instance->sym, selected, index, value ? value->sym : nil, body);
    }
    if (narrow)
    {
        Node *fallback = mkname(src, value ? value->sym : enter("nil", 0));
        body = styxfieldguard(src, path->tag->ty, owner->tof, instance->sym, selected, body, fallback);
    }
    return body ? styxrecordfn(src, instance, tuple, body) : nil;
}


/* EN: Resolve the exact tag even when several labels share a native layout.
 * RU: Определить точный тег, даже если несколько имён имеют общую нативную раскладку. */
static Decl *styxrecordchoice(Src *src, Type *owner, Type *type, Type *variant)
{
    Decl *instance = styxfieldarg(src, "owner", owner);
    Decl *number = mkdecl(src, Dfield, tint);
    number->next = mkdecl(src, Dfield, tstring);
    Type *tuple = mktype(&src->start, &src->stop, Ttuple, nil, number);
    Node *body = styxfieldreturn(src, 0, mkname(src, enter("nil", 0)));
    Sym *selected = enter(".record_tag", 0);
    for (Decl *tag = type->tags; tag; tag = tag->next)
    {
        if (variant && tag->ty != variant)
        {
            continue;
        }
        Node *matches = mkbin(Oeq, mkname(src, selected), mkconst(src, tag->tag));
        Node *name = mksconst(src, enterstring(strdup(tag->sym->name), tag->sym->len));
        Node *result = styxfieldreturn(src, tag->tag+1, name);
        body = mkbin(Oseq, mkbin(Oif, matches, mkunary(Oseq, result)), body);
    }
    Node *actual = mkunary(Otagof, mkname(src, instance->sym));
    Node *capture = mkbin(Odas, mkname(src, selected), actual);
    return styxrecordfn(src, instance, tuple, mkbin(Oseq, capture, body));
}

static Node *styxrecordlists(Src *src, Type *row, Type *inlinearray, StyxRecordPlan *plan, int depth, int keys);


#include "styx_inline_check.inc"


/* EN: Enter the shared builder with a captured reference or array and its checked layout.
 * RU: Войти в общий построитель с захваченной ссылкой или массивом и проверенной раскладкой. */
static Decl *styxrecordexpand(Src *src, Type *owner, const StyxRecordPath *path,
    StyxRecordPlan *plan, int depth, int keys)
{
    Type *child = path->members[path->depth - 1]->ty;
    int array = child->kind == Tarray;
    Type *inlinearray = array && child->tof->kind == Tadt ? child : nil;
    Type *row = inlinearray ? styxinlineowner(src, child) : array ? child->tof : child;
    Node *layout = styxrecordlists(src, row, inlinearray, plan,
        depth + 1, keys + path->depth + array);
    if (inlinearray)
    {
        layout = styxinlinerows(src, child, row, layout);
    }
    Decl *reader = layout ? styxrecordaccess(src, owner, path) : nil;
    const char *method = inlinearray ? "appendinline" : array ? "appendrows" : "appendrow";
    Decl *append = namedot(plan->adapter->ids, enter((char *)method, 0));
    if (!reader || !append)
    {
        return nil;
    }
    /* EN: Keep the typed tuple return in its own Dis frame while building the next layout.
     * RU: Сохранить типизированный возврат кортежа в отдельном кадре Dis при построении следующей раскладки. */
    reader->caninline = -1;
    Decl *instance = styxfieldarg(src, ".row_owner", owner);
    Decl *adapter = styxfieldarg(src, ".row_adapter", plan->adapter);
    Decl *build = styxfieldarg(src, ".row_build", append->ty->ids->ty);
    Decl *branch = styxfieldarg(src, ".row_branch", append->ty->ids->next->ty);
    Decl *prefix = styxfieldarg(src, ".row_prefix", tstring);
    instance->next = adapter;
    adapter->next = build;
    build->next = branch;
    branch->next = prefix;
    Sym *input = enter(".row_input", 0);
    Node *read = mkbin(Ocall, mkdeclname(src, reader), mkunary(Oseq, mkname(src, instance->sym)));
    Node *capture = mkbin(Odas, mkname(src, input), read);
    Node *arguments = mkbin(Oseq, mkname(src, input), layout);
    arguments = mkbin(Oseq, mkname(src, prefix->sym), arguments);
    arguments = mkbin(Oseq, mkname(src, branch->sym), arguments);
    arguments = mkbin(Oseq, mkname(src, build->sym), arguments);
    Node *member = mkbin(Omdot, mkname(src, adapter->sym), mkname(src, append->sym));
    Node *invoke = mkbin(Ocall, member, arguments);
    return styxrecordfn(src, instance, tnone, mkbin(Oseq, capture, invoke));
}


/* EN: Build one layout, rejecting recursion via nested arrays before checking generated functions.
 * RU: Построить раскладку, отклоняя рекурсию через вложенные массивы до проверки функций. */
static Node *styxrecordlists(Src *src, Type *row, Type *inlinearray, StyxRecordPlan *plan, int depth, int keys)
{
    StyxRecordPath leaves[STYX_RECORD_FIELDS];
    StyxRecordPath root = {0};
    Type *ancestors[STYX_RECORD_DEPTH];
    int count = 0;
    Type *type = inlinearray ? inlinearray->tof : row->kind == Tref ? row->tof : nil;
    Type *variant = type && type->kind == Tadtpick ? type : nil;
    if (variant)
    {
        type = variant->decl->dot->ty;
    }
    if (depth == STYX_RECORD_DEPTH || keys > STYX_RECORD_KEYS || !type || (inlinearray && type->tags) ||
        !styxrecordfields(type, variant, ancestors, root, leaves, &count))
    {
        return nil;
    }
    for (int i = 0; i < depth; ++i)
    {
        if (plan->rows[i] == type)
        {
            return nil;
        }
    }
    plan->rows[depth] = type;
    if ((plan->fields += count) > STYX_RECORD_DEPTH * STYX_RECORD_FIELDS)
    {
        return nil;
    }
    Node *lists[STYX_RECORD_KINDS];
    for (int i = 0; i < STYX_RECORD_KINDS; ++i)
    {
        lists[i] = mkname(src, enter("nil", 0));
    }
    for (int i = count - 1; i >= 0; --i)
    {
        StyxRecordPath *path = leaves + i;
        if (keys + path->depth + (path->slot >= 3 && path->slot < STYX_RECORD_CHILD) > STYX_RECORD_KEYS)
        {
            return nil;
        }
        Decl *access = path->slot == STYX_RECORD_CHILD ? styxrecordexpand(src, row, path, plan, depth, keys) :
            styxrecordaccess(src, row, path);
        if (!access)
        {
            return nil;
        }
        int length = strlen(path->name);
        char *name = allocmem(length + 1);
        memcpy(name, path->name, length + 1);
        Node *key = mksconst(src, enterstring(name, length));
        Node *method = mkdeclname(src, access);
        Node *branch = mkconst(src, path->tag ? path->tag->tag+1 : 0);
        Node *entry = mkunary(Otuple, mkbin(Oseq, branch, mkbin(Oseq, key, mkunary(Oseq, method))));
        lists[path->slot] = mkbin(Ocons, entry, lists[path->slot]);
    }
    Node *choice = mkname(src, enter("nil", 0));
    if (type->tags)
    {
        Decl *select = styxrecordchoice(src, row, type, variant);
        if (!select)
        {
            return nil;
        }
        choice = mkdeclname(src, select);
    }
    Node *tail = mkunary(Oseq, choice);
    for (int i = STYX_RECORD_KINDS - 1; i >= 0; --i)
    {
        tail = mkbin(Oseq, lists[i], tail);
    }
    return tail;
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
    Type *source = owner->ty;
    StyxRecordPlan plan = {0};
    plan.adapter = call->left->left->ty;
    Src *src = &call->src;
    Node *tail = nil;
    if (method == 2 && source->kind == Tarray && source->tof->kind == Tadt)
    {
        Type *row = styxinlineowner(src, source);
        tail = styxinlinerows(src, source, row, styxrecordlists(src, row, source, &plan, 0, 1));
        if (tail)
        {
            Node *callee = call->left;
            Decl *publish = namedot(plan.adapter->ids, enter("publishinline", 0));
            if (!publish)
            {
                tail = nil;
            }
            else
            {
                callee->right = mkdeclname(src, publish);
                Ok checked = echeck(callee, 0, global, call);
                if (!checked.allok)
                {
                    return checked;
                }
            }
        }
    }
    else if (method == 1 || source->kind == Tarray)
    {
        tail = styxrecordlists(src, method == 2 ? source->tof : source, nil, &plan, 0, method == 2);
    }
    if (!tail)
    {
        Ok refused = {0, 0};
        nerror(owner, "Styxfield projection requires acyclic ref ADT rows with scalar leaves and supported array paths");
        return refused;
    }
    Ok checked = echeck(tail, 0, global, nil);
    if (checked.allok)
    {
        last->right = tail;
    }
    return checked;
}
