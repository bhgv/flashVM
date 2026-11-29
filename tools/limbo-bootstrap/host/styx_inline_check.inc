/* Copyright (c) 2026 bhgv
 * EN: Capture inline Limbo array positions for Styxfield without copying records.
 * RU: Захватывать позиции массивов Limbo для Styxfield без копирования записей.
 */

/* EN: Generate the owner type holding the original inline array and one exact index.
 * RU: Создать тип владельца, хранящий исходный встроенный массив и точный индекс. */
static Type *styxinlineowner(Src *src, Type *array)
{
    Decl *fields = mkdecl(src, Dfield, array);
    fields->next = mkdecl(src, Dfield, tint);
    Type *tuple = mktype(&src->start, &src->stop, Ttuple, nil, fields);
    return usetype(validtype(mktype(&src->start, &src->stop, Tref, tuple, nil), nil));
}


/* EN: Prepend typed callbacks for extent and inline slot capture to the layout.
 * RU: Добавить типизированные функции длины и захвата встроенной строки перед раскладкой. */
static Node *styxinlinerows(Src *src, Type *array, Type *row, Node *layout)
{
    if (!layout)
    {
        return nil;
    }
    Decl *items = styxfieldarg(src, ".inline_items", array);
    Node *length = mkunary(Olen, mkname(src, items->sym));
    Decl *extent = styxrecordfn(src, items, tint, mkunary(Oret, length));
    items = styxfieldarg(src, ".inline_items", array);
    Decl *index = styxfieldarg(src, ".inline_index", tint);
    items->next = index;
    Node *pair = mkbin(Oseq, mkname(src, items->sym), mkunary(Oseq, mkname(src, index->sym)));
    Node *body = mkunary(Oret, mkunary(Oref, mkunary(Otuple, pair)));
    Decl *slot = styxrecordfn(src, items, row, body);
    if (!extent || !slot)
    {
        return nil;
    }
    return mkbin(Oseq, mkdeclname(src, extent), mkbin(Oseq, mkdeclname(src, slot), layout));
}


/* EN: Recognize a checked scalar field reached through an inline array index.
 * RU: Распознать проверенное скалярное поле, выбранное по индексу массива. */
static Node *styxinlineselection(Node *node, StyxRecordPath *path)
{
    path->slot = styxrecordkind(node->ty);
    if (path->slot < 0 || path->slot >= 3)
    {
        return nil;
    }
    Decl *members[STYX_RECORD_DEPTH];
    while (node->op == Odot)
    {
        Decl *member = node->right->decl;
        if (path->depth == STYX_RECORD_DEPTH || !member || member->store != Dfield)
        {
            return nil;
        }
        members[path->depth++] = member;
        node = node->left;
    }
    if (!path->depth || node->op != Oindex || node->left->ty->kind != Tarray ||
        node->ty->kind != Tadt || node->ty->tags)
    {
        return nil;
    }
    for (int i = 0; i < path->depth; ++i)
    {
        path->members[i] = members[path->depth - 1 - i];
    }
    return node;
}


/* EN: Preserve single evaluation of the buffer and index, then capture the exact scalar.
 * RU: Вычислить буфер и индекс один раз, затем захватить точный скаляр. */
static Ok styxinlinecapture(Node *target, Node *index, const StyxRecordPath *path)
{
    Node *owner = styxfieldindexowner(index);
    Decl *accessor = styxrecordaccess(&target->src, owner->ty, path);
    return styxfieldpair(target, owner, accessor);
}
