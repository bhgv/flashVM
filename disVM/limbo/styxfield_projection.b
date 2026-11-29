# Copyright (c) 2026 bhgv
# EN: Materialize a native record projection as an Object/Array graph and exact live paths.
# RU: Представить нативную запись как граф Object/Array с точными живыми путями.


# EN: One temporary shape node, with names chosen by the Limbo compiler.
# RU: Временный узел формы с именами из компилятора Limbo.
Projection: adt
{
    name: string; # Own field name or decimal index in the parent.
    length: int; # -1 for Object, otherwise the held native Array length.
    field: ref Field; # Live scalar leaf; nil identifies a container.
    children: list of ref Projection; # Own shape children in reverse insertion order.
    alias: ref Projection; # Earlier canonical row, if this index shares its native identity.
    id: int; # Assigned graph index, or -1 before numbering.
    nullslot: int; # A nil record array element encoded as null.
    literal: string; # Snapshot of the exact native pick label.
};


# EN: Separate portable node numbering from the exact live attachment table.
# RU: Разделить нумерацию переносимых узлов и таблицу точных живых вложений.
ProjectionBuilder: adt
{
    nodes: array of ref Styxvalue->Node; # Preallocated bound for graph containers.
    attachments: array of ref Styxnamed->Attachment; # Preallocated exact leaf count.
    nodecount: int; # Next free graph node index.
    leafcount: int; # Next free attachment index.
};


# EN: Allocate an unnumbered branch with its own parent key.
# RU: Выделить ненумерованную ветку с собственным ключом в родителе.
projectbranch(name: string): ref Projection
{
    return ref Projection(name, -1, nil, nil, nil, -1, 0, nil);
}


# EN: Allocate a scalar leaf borrowing its complete publication.
# RU: Выделить скалярный лист с заимствованием полной публикации.
projectleaf(name: string, field: ref Field): ref Projection
{
    branch := projectbranch(name);
    branch.field = field;
    return branch;
}


# EN: Resolve each compiler-emitted name, creating the required Object ancestors.
# RU: Разрешить имена компилятора, создавая необходимые родительские Object.
projectionpath(root: ref Projection, path: string): ref Projection
{
    (nil, parts) := sys->tokenize(path, ".");
    if (parts == nil) {
        raise "empty Styxfield path";
    }
    for (; parts != nil; parts = tl parts) {
        name := hd parts;
        if (root.field != nil || root.literal != nil || root.length >= 0 ||
            name == "__proto__" || name == "__constructor__") {
            raise "overlapping or reserved Styxfield path";
        }
        child: ref Projection;
        for (siblings := root.children; siblings != nil; siblings = tl siblings) {
            if ((hd siblings).name == name) {
                child = hd siblings;
                break;
            }
        }
        if (child == nil) {
            child = projectbranch(name);
            root.children = child :: root.children;
        }
        root = child;
    }
    if (root.field != nil || root.literal != nil || root.children != nil || root.length >= 0) {
        raise "duplicate Styxfield path";
    }
    return root;
}


# EN: Return the live leaf's typed keys in the root-to-leaf order of the wire.
# RU: Вернуть типизированные ключи живого поля в порядке от корня.
projectionkeys(path: list of ref Styxnamed->Tablekey): array of ref Styxnamed->Tablekey
{
    keys := array[len path] of ref Styxnamed->Tablekey;
    for (i := len keys; i > 0; --i) {
        keys[i-1] = hd path;
        path = tl path;
    }
    return keys;
}


# EN: Emit a portable subtree and append each scalar leaf to the attachment table.
# RU: Записать переносимое поддерево и добавить каждое скалярное поле в таблицу вложений.
projectnode(tree: ref Projection, build: ref ProjectionBuilder,
    path: list of ref Styxnamed->Tablekey, tables: int): ref Styxvalue->Value
{
    v: Styxvalue;
    named: Styxnamed;
    Attachment, Tablekey: import named;
    Field, Node, Slot, Tableaccess, Value: import v;
    if (tree.field != nil) {
        keys := projectionkeys(path);
        build.attachments[build.leafcount++] = ref Attachment.Modref(keys, tree.field.reference);
        return ref Value.Undefinedval(0);
    }
    if (tree.literal != nil) {
        return ref Value.Textual(array of byte tree.literal);
    }
    if (tree.nullslot) {
        return ref Value.Nullval(0);
    }
    if (tree.alias != nil) {
        if (tree.alias.id < 0) {
            raise "unresolved Styxfield record alias";
        }
        return ref Value.Link(tree.alias.id);
    }
    id := build.nodecount++;
    if (id >= len build.nodes) {
        raise "too many Styxfield projection containers";
    }
    tree.id = id;
    count := len tree.children;
    if (tree.length >= 0) {
        slots := array[count] of Slot;
        children := array[count] of ref Projection;
        for (remaining := tree.children; remaining != nil; remaining = tl remaining) {
            child := hd remaining;
            children[int child.name] = child;
        }
        for (index := 0; index < count; ++index) {
            key := ref Tablekey(Styxnamed->NumericKey, nil, big index);
            slots[index] = Slot(big index, projectnode(children[index], build, key :: path, tables));
        }
        build.nodes[id] = ref Node(Styxvalue->Arraykind, big tree.length, nil, slots, nil);
    } else {
        fields := array[count] of Field;
        access: array of Tableaccess;
        for (remaining := tree.children; remaining != nil; remaining = tl remaining) {
            child := hd remaining;
            key := ref Tablekey(Styxnamed->TextKey, child.name, big 0);
            fields[--count] = Field(child.name, projectnode(child, build, key :: path, tables));
            if (child.literal != nil) {
                access = array[] of {Tableaccess(child.name, Styxvalue->Constname)};
            }
        }
        kind := Styxvalue->Objectkind;
        if (tables) {
            kind = Styxvalue->Tablekind;
        }
        build.nodes[id] = ref Node(kind, big 0, fields, nil, access);
    }
    return ref Value.Link(id);
}


# EN: Finalize a complete projection with up to 64 static paths of eight named steps.
# RU: Завершить проекцию из не более 64 статических путей по восемь имён.
projectionmessage(root: ref Projection, count, tables: int): ref Styxnamed->Message
{
    v := load Styxvalue Styxvalue->PATH;
    named: Styxnamed;
    Node, DataGraph: import v;
    Attachment, Message: import named;
    if (v == nil) {
        raise "cannot load Styxvalue for a record projection";
    }
    v->init();
    build := ref ProjectionBuilder(array[1+GroupMax*8] of ref Node, array[count] of ref Attachment, 0, 0);
    value := projectnode(root, build, nil, tables);
    graph := v->build(ref DataGraph(value, build.nodes[:build.nodecount]));
    if (count == 0) {
        return ref Message.Data(graph);
    }
    return ref Message.Structure(graph, build.attachments);
}


# EN: Assemble the shape of an ordinary scalar array from its existing publications.
# RU: Собрать форму обычного массива скаляров из существующих публикаций.
arraymessage(group: ref Group): ref Styxnamed->Message
{
    root := projectbranch(nil);
    root.length = len group.fields;
    for (i := 0; i < root.length; ++i) {
        root.children = projectleaf(string i, group.fields[i]) :: root.children;
    }
    return projectionmessage(root, root.length, 0);
}
