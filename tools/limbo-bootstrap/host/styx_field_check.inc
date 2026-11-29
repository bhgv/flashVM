/* Copyright (c) 2026 bhgv
 * EN: Capture a native scalar field or array slot as a typed receiver and accessor function.
 * RU: Захватывать поле или элемент массива в типизированный получатель и функцию доступа.
 */


/* EN: Build an owned parameter declaration for a generated private function.
 * RU: Создать объявление параметра для сгенерированной закрытой функции. */
static Decl *styxfieldarg(Src *src, char *name, Type *type)
{
    Decl *arg = mkids(src, enter(name, 0), type, nil);
    arg->store = Darg;
    arg->scope = ScopeGlobal + 1; /* Checked after returning to the module scope. */
    return arg;
}


/* EN: Build a parsed access to a native field or a captured array slot.
 * RU: Построить обращение к нативному полю или захваченному элементу массива. */
static Node *styxfieldselect(Src *src, Sym *owner, Sym *member, int indexed)
{
    return mkbin(indexed ? Oindex : Odot, mkname(src, owner), mkname(src, member));
}


/* EN: Return one standard (accepted, value) tuple. Borrow the value AST.
 * RU: Вернуть обычный кортеж (принято, значение). value заимствуется. */
static Node *styxfieldreturn(Src *src, int accepted, Node *value)
{
    Node *members = mkbin(Oseq, mkconst(src, accepted), mkunary(Oseq, value));
    return mkunary(Oret, mkunary(Otuple, members));
}


/* EN: Guard a tagged field with a normal pick before executing body. The
 * function reference can outlive the original narrowing scope.
 * RU: Проверить тег обычным pick до выполнения body. Ссылка на функцию
 * может пережить область первоначального сужения типа. */
static Node *styxfieldguard(Src *src, Type *variant, Type *base, Sym *instance, Sym *picked, Node *body, Node *refused)
{
    Node *qualifiers = nil;
    for (Decl *tag = base->tags; tag; tag = tag->next)
    {
        if (tequal(tag->ty, variant))
        {
            Node *name = mkname(src, tag->sym);
            qualifiers = qualifiers ? mkbin(Oseq, name, qualifiers) : mkunary(Oseq, name);
        }
    }
    if (!qualifiers)
    {
        error(src->start, "native field capture has no matching ADT tag");
        return nil;
    }
    Node *arm = mkbin(Olabel, qualifiers, mkscope(body));
    Node *bind = mkbin(Odas, mkname(src, picked), mkname(src, instance));
    Node *guard = mkbin(Opick, bind, mkunary(Oseq, arm));
    return mkbin(Oseq, guard, styxfieldreturn(src, 0, refused));
}


/* EN: Extract a captured array and offset. Refuse nil or an invalid offset.
 * RU: Извлечь захваченный массив и индекс. Отклонить nil или неверный индекс. */
static Node *styxfieldbounds(Src *src, Sym *capture, Sym *array, Sym *index, Sym *value, Node *body)
{
    Node *members = mkbin(Oseq, mkname(src, array), mkunary(Oseq, mkname(src, index)));
    Node *binding = mkbin(Odas, mkunary(Otuple, members), mkunary(Oind, mkname(src, capture)));
    Node *missing = mkbin(Oeq, mkname(src, array), mkname(src, enter("nil", 0)));
    Node *negative = mkbin(Olt, mkname(src, index), mkconst(src, 0));
    Node *large = mkbin(Ogeq, mkname(src, index), mkunary(Olen, mkname(src, array)));
    Node *invalid = mkbin(Ooror, missing, mkbin(Ooror, negative, large));
    Node *fallback = mkname(src, value ? value : enter("nil", 0));
    Node *refusal = mkbin(Oif, invalid, mkunary(Oseq, styxfieldreturn(src, 0, fallback)));
    return mkbin(Oseq, binding, mkbin(Oseq, refusal, body));
}


/* EN: Append a checked-signature function for the normal body-checking pass.
 * The getter and setter operate on the owner passed to the existing runtime.
 * RU: Добавить функцию с проверенной сигнатурой для обычной проверки тела.
 * Чтение и запись работают с владельцем, переданным существующему модулю. */
static Decl *styxfieldaccessor(Src *src, Type *owner, Node *selection)
{
    char name[64];
    snprint(name, sizeof name, ".styxfield.%d", nfns);
    int indexed = selection->op == Oindex;
    Type *scalar = selection->ty;
    Type *variant = owner->tof->kind == Tadtpick ? owner->tof : nil;
    Type *base = variant ? variant->decl->dot->ty : owner->tof;
    Type *parameter = variant ? usetype(mktype(&src->start, &src->stop, Tref, base, nil)) : owner;
    Decl *instance = styxfieldarg(src, "owner", parameter);
    Decl *operation = styxfieldarg(src, "operation", tint);
    Decl *value = styxfieldarg(src, "value", scalar);
    instance->next = operation;
    operation->next = value;

    Decl *accepted = mkdecl(src, Dfield, tint);
    accepted->next = mkdecl(src, Dfield, scalar);
    Type *tuple = mktype(&src->start, &src->stop, Ttuple, nil, accepted);
    Type *type = usetype(validtype(mktype(&src->start, &src->stop, Tfn, tuple, instance), nil));
    Decl *accessor = styxfieldarg(src, name, type);
    accessor->store = Dfn;
    accessor->scope = ScopeGlobal;

    Node *writing = mkbin(Oeq, mkname(src, operation->sym), mkconst(src, 1));
    Sym *bound = variant ? enter(".field_owner", 0) : instance->sym;
    if (indexed)
    {
        bound = enter(".field_array", 0);
    }
    Sym *member = indexed ? enter(".field_index", 0) : selection->right->decl->sym;
    Node *write = mkbin(Oas, styxfieldselect(src, bound, member, indexed), mkname(src, value->sym));
    Node *conditional = mkbin(Oif, writing, mkunary(Oseq, write));
    Node *result = styxfieldreturn(src, 1, styxfieldselect(src, bound, member, indexed));
    Node *body = mkbin(Oseq, conditional, result);
    if (indexed)
    {
        body = styxfieldbounds(src, instance->sym, bound, member, value->sym, body);
    }
    if (variant)
    {
        Node *refused = scalar == tint ? mkconst(src, 0) : mkname(src, value->sym);
        body = styxfieldguard(src, variant, base, instance->sym, bound, body, refused);
        if (!body)
        {
            return nil;
        }
    }
    Node *function = fndecl(mkdeclname(src, accessor), type, body);
    if (!fnchk(function))
    {
        return nil;
    }

    fns = reallocmem(fns, ((ulong)nfns + 1) * sizeof *fns);
    fns[nfns++] = accessor;
    return accessor;
}


/* EN: Recognize a checked scalar location whose original storage can be retained.
 * RU: Распознать скалярную позицию, для которой можно удержать исходное хранилище. */
static int styxfieldoperand(Node *selection)
{
    Type *type = selection->ty;
    if (type != tint && type != tbig && type != tstring)
    {
        return 0;
    }
    if (selection->op == Oindex)
    {
        return selection->left->ty->kind == Tarray;
    }
    if (selection->op != Odot || selection->right->decl->store != Dfield)
    {
        return 0;
    }
    Type *owner = selection->left->ty;
    return owner->kind == Tref && (owner->tof->kind == Tadt || owner->tof->kind == Tadtpick);
}


/* EN: Build one ordinary managed reference owning the evaluated array and index.
 * RU: Построить управляемую ссылку, хранящую вычисленные массив и индекс. */
static Node *styxfieldindexowner(Node *selection)
{
    Src *src = &selection->src;
    Node *tail = mkunary(Oseq, selection->right);
    tail->ty = tnone;
    Node *items = mkbin(Oseq, selection->left, tail);
    items->ty = tnone;
    Node *tuple = mkunary(Otuple, items);
    tuple->ty = usetype(mktype(&src->start, &src->stop, Ttuple, nil, tuplefields(items)));
    Node *retained = mkunary(Oref, tuple);
    retained->ty = usetype(mktype(&src->start, &src->stop, Tref, tuple->ty, nil));
    return retained;
}


/* EN: Publish the staged typed owner and field callback as a single capture.
 * RU: Выдать подготовленного типизированного владельца и аксессор одной парой. */
static Ok styxfieldpair(Node *target, Node *owner, Decl *accessor)
{
    if (!accessor)
    {
        Ok refused = {0, 0};
        target->ty = terror;
        return refused;
    }
    Node *function = mkdeclname(&target->src, accessor);
    fnref(function, accessor);
    Node *tail = mkunary(Oseq, function);
    tail->ty = tnone;
    Node *pair = mkbin(Oseq, owner, tail);
    pair->ty = tnone;
    target->op = Otuple;
    target->left = pair;
    target->ty = usetype(mktype(&target->src.start, &target->src.stop, Ttuple, nil, tuplefields(pair)));
    Ok captured = {1, 1};
    return captured;
}


/* EN: Capture the evaluated receiver and its selected scalar.
 * RU: Захватить вычисленного владельца и выбранный скаляр. */
static Ok styxfieldcapture(Node *target, Node *selection)
{
    Node *owner = selection->op == Oindex ? styxfieldindexowner(selection) : selection->left;
    Decl *accessor = styxfieldaccessor(&selection->src, owner->ty, selection);
    return styxfieldpair(target, owner, accessor);
}
