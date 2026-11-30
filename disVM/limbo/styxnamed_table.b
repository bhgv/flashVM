# Copyright (c) 2026 bhgv
# EN: Provide indexed live views over portable Array, Object and hybrid table data.
# RU: Дать живые индексируемые представления переносимых Array, Object и гибридных таблиц.

Minint: con real -2147483648; # Exact minimum for the scalar int cast.
Maxint: con real 2147483647; # Exact maximum for the scalar int cast.


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.view(cell: self ref Cell): ref Table
{
    frame := cell.payload();
    keys := refkeys(frame, 1);
    return ref Table(adopt(frame), keys, nil);
}


# EN: Extend a borrowed table path by one immutable key, retaining the same Cell.
# RU: Добавить неизменяемый ключ к заимствованному пути, удерживая ту же Cell.
extend(table: ref Table, key: ref Tablekey): ref Table
{
    count := len table.keys;
    if (count >= Pathkeys) {
        raise "Styxnamed Table path is too deep";
    }
    keys := array[count+1] of ref Tablekey;
    keys[0:] = table.keys;
    keys[count] = key;
    return ref Table(table.cell, keys, table.projection);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.selectname(table: self ref Table, name: string): ref Table
{
    return extend(table, ref Tablekey(Namekey, name, big -1));
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.selectindex(table: self ref Table, index: int): ref Table
{
    return table.selectbig(big index);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.selectbig(table: self ref Table, index: big): ref Table
{
    if (index < big 0 || index > Maxindex) {
        raise "Styxnamed Table index is out of range";
    }
    return extend(table, ref Tablekey(Indexkey, nil, index));
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.capture(table: self ref Table): ref Cell
{
    (selected, nil) := projectionroute(table);
    if (selected == nil || selected.cell == nil) {
        raise "Styxnamed projection path has no registered Cell";
    }
    return adopt(pathframe(selected.cell.payload(), selected.keys));
}


# EN: Resolve key's domain on node. Hybrid string keys keep their identity.
# RU: Разрешить пространство key для node. Строки гибридной таблицы сохраняются.
tableindex(node: ref Node, key: ref Tablekey): big
{
    if (key.kind == Indexkey) {
        return key.index;
    }
    if (key.kind == Legacykey || node.kind != Styxvalue->Tablekind) {
        return pathindex(key.name);
    }
    return big -1;
}


# EN: Resolve the first count keys against graph's owned data nodes.
# RU: Разрешить первые count ключей по узлам собственных данных graph.
tablewalk(graph: ref DataGraph, keys: array of ref Tablekey, count: int): ref Value
{
    selected := graph.root;
    for (i := 0; i < count; ++i) {
        node := pathnode(graph, selected);
        key := keys[i];
        selected = readslot(node, key.name, tableindex(node, key));
    }
    return selected;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.val(table: self ref Table): ref Value
{
    (selected, scalar) := projectionroute(table);
    if (scalar != nil) {
        return boxexport(scalar);
    }
    if (selected.projection != nil) {
        return projectionval(selected);
    }
    table = selected;
    v := codec();
    submit(table.cell.fd, Getcell, nil);
    return tableval(v, readframe(table.cell.fd, Maxframe), table.keys);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
typeof(table: ref Table): string
{
    if (table == nil) {
        return "null";
    }
    (selected, scalar) := projectionroute(table);
    if (scalar != nil) {
        case scalar.kind {
        Styxmodref->Int =>
            return "int";
        Styxmodref->Big =>
            return "big";
        Styxmodref->String =>
            return "string";
        }
        raise "unknown Styxnamed export type";
    }
    return value_type(selected.val());
}


# EN: Resolve a portable value or the actual root type of its validated graph.
# RU: Определить переносимый тип значения или корня проверенного графа.
value_type(value: ref Value): string
{
    pick item := value {
    Numeric =>
        return "real";
    Textual =>
        return "string";
    Logical =>
        return "boolean";
    Nullval =>
        return "null";
    Undefinedval =>
        return "undefined";
    Graph =>
        graph := codec()->inspect(item.bytes);
        if (graph != nil) {
            pick root := graph.root {
            Link =>
                case graph.nodes[root.index].kind {
                Styxvalue->Tablekind =>
                    return "Table";
                Styxvalue->Arraykind =>
                    return "Array";
                Styxvalue->Objectkind =>
                    return "Object";
                }
            * =>
                return value_type(root);
            }
        }
        return "Graph";
    }
    raise "unknown Styxnamed Table value type";
}


# EN: Decode the selected atom or rebuild the reachable part of a sampled graph.
# RU: Декодировать выбранный атом или собрать достижимую часть графа снимка.
tableval(v: Styxvalue, frame: array of byte, keys: array of ref Tablekey): ref Value
{
    if (!len keys) {
        return v->decode(frame);
    }
    graph := pathgraph(v, frame);
    selected := tablewalk(graph, keys, len keys);
    pick link := selected {
    Link =>
        return v->build(ref DataGraph(selected, graph.nodes));
    }
    return selected;
}


# EN: Stage one mutation on an independent graph. A same-graph source can form an alias or cycle.
# RU: Подготовить правку на отдельном графе. Источник в том же графе может создать алиас или цикл.
editgraph(v: Styxvalue, frame: array of byte, table: ref Table, encoded: array of byte,
    source: ref Table): ref Value
{
    count := len table.keys;
    graph := pathgraph(v, frame);
    next: ref Value;
    if (source == nil) {
        next = pathval(v, graph, encoded);
    } else {
        next = tablewalk(graph, source.keys, len source.keys);
    }
    if (!count) {
        graph.root = next;
    } else {
        node := pathnode(graph, tablewalk(graph, table.keys, count-1));
        key := table.keys[count-1];
        writeslot(node, key.name, tableindex(node, key), next);
    }
    return v->build(graph);
}


# EN: Commit to the local graph or use the shared cell's revision to publish an edit.
# RU: Сохранить локальную правку или записать её в общую ячейку с проверкой ревизии.
writetable(table: ref Table, encoded: array of byte, source: ref Table)
{
    v := codec();
    if (table.projection != nil) {
        if (!table.projection.local) {
            raise "Styxnamed projection snapshot is read-only";
        }
        if (!len table.keys && source == nil) {
            table.projection.snapshot = v->decode(encoded);
        } else {
            graph := editgraph(v, v->encode(table.projection.snapshot), table, encoded, source);
            table.projection.snapshot = graph;
        }
        return;
    }
    if (!len table.keys && source == nil) {
        submit(table.cell.fd, Setcell, encoded);
        return;
    }
    for (attempt := 0; attempt < Pathattempts; ++attempt) {
        (revision, root) := sampleroot(table.cell);
        graph := editgraph(v, root, table, encoded, source);
        if (commitroot(table.cell, revision, v->encode(graph))) {
            return;
        }
    }
    raise "Styxnamed Table assignment conflicted repeatedly";
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.putval(table: self ref Table, val: ref Value)
{
    (selected, scalar) := projectionroute(table);
    if (scalar != nil) {
        writeexport(scalar, val);
        return;
    }
    writetable(selected, codec()->encode(val), nil);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.asint(table: self ref Table): int
{
    number := table.asreal();
    if (!(number >= Minint && number <= Maxint) || real int number != number) {
        raise "Styxnamed Table value is not an exact int";
    }
    return int number;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.asbig(table: self ref Table): big
{
    return valbig(table.val());
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.asreal(table: self ref Table): real
{
    pick item := table.val() {
    Numeric =>
        return item.value;
    }
    raise "Styxnamed Table value is not a Number";
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.asstring(table: self ref Table): string
{
    pick item := table.val() {
    Textual =>
        return pathname(item.bytes);
    Nullval =>
        if (table.projection != nil) {
            return nil;
        }
    }
    raise "Styxnamed Table value is not a string";
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.putint(table: self ref Table, val: int): int
{
    table.putreal(real val);
    return val;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.putbig(table: self ref Table, val: big): big
{
    table.putval(bigval(val));
    return val;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.putreal(table: self ref Table, val: real): real
{
    table.putval(ref Value.Numeric(val));
    return val;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.putstring(table: self ref Table, val: string): string
{
    if (val == nil && table.projection != nil) {
        table.putval(ref Value.Nullval(0));
    } else {
        table.putval(codec()->text(val));
    }
    return val;
}


# EN: Compare the issuing token of two live Cell leases on the paired mount.
# RU: Сравнить жетон двух живых аренд Cell в парном подключении.
sametablecell(left, right: ref Cell): int
{
    if (left == nil || right == nil || left.fd == nil || right.fd == nil) {
        return 0;
    }
    for (i := 1; i <= Token; ++i) {
        if (left.frame[i] != right.frame[i]) {
            return 0;
        }
    }
    return 1;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.puttable(table: self ref Table, source_table: ref Table): ref Table
{
    if (source_table == nil) {
        raise "missing Styxnamed Table assignment source";
    }
    (target, nil) := projectionroute(table);
    (source, nil) := projectionroute(source_table);
    if (target != nil && source != nil &&
        (sametablecell(target.cell, source.cell) ||
        (target.projection != nil && target.projection.local && target.projection == source.projection))) {
        writetable(target, nil, source);
    } else {
        table.putval(source_table.val());
    }
    return source_table;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Table.close(table: self ref Table)
{
    if (table.projection == nil) {
        table.cell.close();
    } else {
        table.projection.closed = 1;
        table.projection.snapshot = nil;
        table.projection.graph = nil;
        table.projection.slots = nil;
    }
}
