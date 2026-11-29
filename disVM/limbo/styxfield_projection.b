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
        if (root.field != nil || root.length >= 0 || name == "__proto__" || name == "__constructor__") {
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
            child = ref Projection(name, -1, nil, nil);
            root.children = child :: root.children;
        }
        root = child;
    }
    if (root.field != nil || root.children != nil || root.length >= 0) {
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
    path: list of ref Styxnamed->Tablekey): ref Styxvalue->Value
{
    v: Styxvalue;
    named: Styxnamed;
    Attachment, Tablekey: import named;
    Field, Node, Slot, Value: import v;
    if (tree.field != nil) {
        keys := projectionkeys(path);
        build.attachments[build.leafcount++] = ref Attachment.Modref(keys, tree.field.reference);
        return ref Value.Undefinedval(0);
    }
    id := build.nodecount++;
    count := len tree.children;
    if (tree.length >= 0) {
        slots := array[count] of Slot;
        for (remaining := tree.children; remaining != nil; remaining = tl remaining) {
            child := hd remaining;
            index := int child.name;
            key := ref Tablekey(Styxnamed->NumericKey, nil, big index);
            slots[index] = Slot(big index, projectnode(child, build, key :: path));
        }
        build.nodes[id] = ref Node(Styxvalue->Arraykind, big tree.length, nil, slots);
    } else {
        fields := array[count] of Field;
        for (remaining := tree.children; remaining != nil; remaining = tl remaining) {
            child := hd remaining;
            key := ref Tablekey(Styxnamed->TextKey, child.name, big 0);
            fields[--count] = Field(child.name, projectnode(child, build, key :: path));
        }
        build.nodes[id] = ref Node(Styxvalue->Objectkind, big 0, fields, nil);
    }
    return ref Value.Link(id);
}


# EN: Finalize a complete projection with up to 64 static paths of eight named steps.
# RU: Завершить проекцию из не более 64 статических путей по восемь имён.
projectionmessage(root: ref Projection, count: int): ref Styxnamed->Message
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
    value := projectnode(root, build, nil);
    graph := v->build(ref DataGraph(value, build.nodes[:build.nodecount]));
    if (count == 0) {
        return ref Message.Data(graph);
    }
    return ref Message.Structure(graph, build.attachments);
}
