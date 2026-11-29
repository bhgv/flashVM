# Copyright (c) 2026 bhgv
# EN: Protect and delete own Table entries while preserving portable graph metadata.
# RU: Защищать и удалять собственные слоты Table с сохранением метаданных графа.


# EN: Read the exact attribute record shared by both key domains.
# RU: Прочитать точную запись атрибута для обоих пространств ключей.
slotflags(node: ref Node, name: string): int
{
    for (i := 0; i < len node.access; ++i) {
        if (node.access[i].name == name) {
            return node.access[i].flags;
        }
    }
    return 0;
}


# EN: Disallow replacing a protected own slot or changing a fixed container.
# RU: Запретить замену защищённого собственного слота и изменение фиксированного контейнера.
tableprotected(node: ref Node, name: string, index: big): int
{
    if (node.kind != Styxvalue->Tablekind) {
        return 0;
    }
    if (slotflags(node, nil) & Styxvalue->Readonly) {
        return 1;
    }
    if (index >= big 0) {
        return (slotflags(node, string index) & Styxvalue->Constindex) != 0;
    }
    return (slotflags(node, name) & Styxvalue->Constname) != 0;
}


# EN: Add one access bit to a local snapshot, publishing after full graph validation.
# RU: Добавить бит доступа к локальному снимку и опубликовать после проверки графа.
protecttable(table: ref Table, whole: int)
{
    if (table == nil || table.projection == nil || table.projection.closed || !table.projection.local) {
        raise "Table policy can be set only on a local Table";
    }
    v := codec();
    graph := pathgraph(v, v->encode(table.projection.snapshot));
    count := len table.keys;
    if (!whole && !count) {
        raise "Table.lock requires a selected own key";
    }
    node := pathnode(graph, tablewalk(graph, table.keys, count-!whole));
    name: string;
    flags := Styxvalue->Readonly;
    if (!whole) {
        key := table.keys[count-1];
        index := tableindex(node, key);
        name = key.name;
        flags = Styxvalue->Constname;
        if (index >= big 0) {
            name = string index;
            flags = Styxvalue->Constindex;
        }
    }
    for (i := 0; i < len node.access; ++i) {
        if (node.access[i].name == name) {
            node.access[i].flags |= flags;
            table.projection.snapshot = v->build(graph);
            return;
        }
    }
    access := array[len node.access+1] of Tableaccess;
    access[0:] = node.access;
    access[len access-1] = Tableaccess(name, flags);
    node.access = access;
    table.projection.snapshot = v->build(graph);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.lock(table: self ref Table)
{
    protecttable(table, 0);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.seal(table: self ref Table)
{
    protecttable(table, 1);
}


# EN: Remove the exact own member while preserving Array length and other graph edges.
# RU: Удалить точный собственный член, сохраняя длину Array и остальные связи графа.
removeown(graph: ref DataGraph, keys: array of ref Tablekey): int
{
    node := pathnode(graph, tablewalk(graph, keys, len keys-1));
    key := keys[len keys-1];
    index := tableindex(node, key);
    if (tableprotected(node, key.name, index)) {
        return 0;
    }
    if (index >= big 0) {
        for (i := 0; i < len node.slots; ++i) {
            if (node.slots[i].key == index) {
                node.slots[i:] = node.slots[i+1:];
                node.slots = node.slots[:len node.slots-1];
                return 1;
            }
        }
    } else {
        for (j := 0; j < len node.fields; ++j) {
            if (node.fields[j].name == key.name) {
                node.fields[j:] = node.fields[j+1:];
                node.fields = node.fields[:len node.fields-1];
                return 1;
            }
        }
    }
    return 0;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.delete(table: self ref Table): int
{
    (selected, scalar) := projectionroute(table);
    if (selected == nil || scalar != nil || !len selected.keys) {
        return 0;
    }
    v := codec();
    if (selected.projection != nil) {
        projection := selected.projection;
        if (!projection.local) {
            return 0;
        }
        graph := pathgraph(v, v->encode(projection.snapshot));
        if (!removeown(graph, selected.keys)) {
            return 0;
        }
        projection.snapshot = v->build(graph);
        return 1;
    }
    for (attempt := 0; attempt < Pathattempts; ++attempt) {
        (revision, root) := sampleroot(selected.cell);
        graph := pathgraph(v, root);
        if (!removeown(graph, selected.keys)) {
            return 0;
        }
        if (commitroot(selected.cell, revision, v->encode(v->build(graph)))) {
            return 1;
        }
    }
    raise "Styxnamed Table deletion conflicted repeatedly";
}
