/* Copyright (c) 2026 bhgv
 * EN: Capture a native Int32 field as a typed receiver and accessor function.
 * RU: Захватывать поле Int32 в типизированный получатель и функцию доступа.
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


/* EN: Construct the parsed equivalent of one ordinary ADT field access.
 * RU: Построить разобранный эквивалент обычного обращения к полю ADT. */
static Node *styxfielddot(Src *src, Sym *owner, Decl *field)
{
    return mkbin(Odot, mkname(src, owner), mkname(src, field->sym));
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
static Node *styxfieldguard(Src *src, Type *variant, Type *base, Sym *instance, Sym *picked, Node *body)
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
    return mkbin(Oseq, guard, styxfieldreturn(src, 0, mkconst(src, 0)));
}


/* EN: Append a checked-signature function for the normal body-checking pass.
 * The getter and setter operate on the owner passed to the existing runtime.
 * RU: Добавить функцию с проверенной сигнатурой для обычной проверки тела.
 * Чтение и запись работают с владельцем, переданным существующему модулю. */
static Decl *styxfieldaccessor(Src *src, Type *owner, Decl *field)
{
    char name[64];
    snprint(name, sizeof name, ".styxfield.%d", nfns);
    Type *variant = owner->tof->kind == Tadtpick ? owner->tof : nil;
    Type *base = variant ? variant->decl->dot->ty : owner->tof;
    Type *parameter = variant ? usetype(mktype(&src->start, &src->stop, Tref, base, nil)) : owner;
    Decl *instance = styxfieldarg(src, "owner", parameter);
    Decl *operation = styxfieldarg(src, "operation", tint);
    Decl *value = styxfieldarg(src, "value", tint);
    instance->next = operation;
    operation->next = value;

    Decl *accepted = mkdecl(src, Dfield, tint);
    accepted->next = mkdecl(src, Dfield, tint);
    Type *tuple = mktype(&src->start, &src->stop, Ttuple, nil, accepted);
    Type *type = usetype(validtype(mktype(&src->start, &src->stop, Tfn, tuple, instance), nil));
    Decl *accessor = styxfieldarg(src, name, type);
    accessor->store = Dfn;
    accessor->scope = ScopeGlobal;

    Node *writing = mkbin(Oeq, mkname(src, operation->sym), mkconst(src, 1));
    Sym *bound = variant ? enter(".field_owner", 0) : instance->sym;
    Node *write = mkbin(Oas, styxfielddot(src, bound, field), mkname(src, value->sym));
    Node *conditional = mkbin(Oif, writing, mkunary(Oseq, write));
    Node *result = styxfieldreturn(src, 1, styxfielddot(src, bound, field));
    Node *body = mkbin(Oseq, conditional, result);
    if (variant)
    {
        body = styxfieldguard(src, variant, base, instance->sym, bound, body);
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


/* EN: Recognize a checked native Int32 field whose receiver is a ref ADT.
 * RU: Распознать проверенное нативное поле Int32 у получателя ref ADT. */
static int styxfieldoperand(Node *selection)
{
    if (selection->op != Odot || selection->ty != tint ||
        selection->right->decl->store != Dfield)
    {
        return 0;
    }
    Type *owner = selection->left->ty;
    return owner->kind == Tref && (owner->tof->kind == Tadt || owner->tof->kind == Tadtpick);
}


/* EN: Turn target into a typed (owner, function reference) capture of selection.
 * The receiver subtree is moved once into the result expression.
 * RU: Превратить target в захват selection типизированной парой (объект, функция).
 * Выражение получателя переносится в результат один раз. */
static Ok styxfieldcapture(Node *target, Node *selection)
{
    Node *owner = selection->left;
    Decl *accessor = styxfieldaccessor(&selection->src, owner->ty, selection->right->decl);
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
