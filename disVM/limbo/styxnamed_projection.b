# Copyright (c) 2026 bhgv
# EN: Walk structured messages as ordinary Limbo Tables with typed live leaves.
# RU: Обходить структурированные сообщения как Table Limbo с живыми типизированными листьями.


# EN/RU: See styxnamed.m. / См. styxnamed.m.
newtable(): ref Table
{
    v := codec();
    nodes := array[] of {ref Node(Styxvalue->Tablekind, big 0, nil, nil, nil)};
    graph := v->build(ref DataGraph(ref Value.Link(0), nodes));
    return ref Table(nil, nil, ref Projection(graph, nil, nil, 1, 0));
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
project(message: ref Message): ref Table
{
    if (message == nil) {
        raise "missing Styxnamed projection message";
    }
    pick item := message {
    Data =>
        v := codec();
        pick snapshot := item.value {
        Graph =>
            graph := v->inspect(snapshot.bytes);
            if (graph != nil) {
                return ref Table(nil, nil, ref Projection(nil, graph, nil, 0, 0));
            }
        }
        copy := v->decode(v->encode(item.value));
        return ref Table(nil, nil, ref Projection(copy, nil, nil, 0, 0));
    Shared =>
        if (item.cell == nil) {
            raise "missing Styxnamed projection cell";
        }
        return item.cell.view();
    Modref =>
        if (item.reference == nil) {
            raise "missing Styxnamed projected export";
        }
        slots := array[] of {Projectedslot(nil, nil, ref Attachment.Modref(nil, item.reference))};
        return ref Table(nil, nil, ref Projection(nil, nil, slots, 0, 0));
    Structure =>
        v := codec();
        pick snapshot := item.snapshot {
        Graph =>
            graph := v->inspect(snapshot.bytes);
            if (graph != nil) {
                slots := projectslots(graph, item.attachments);
                return ref Table(nil, nil, ref Projection(nil, graph, slots, 0, 0));
            }
        }
        raise "structured Styxnamed projection requires a data graph";
    }
    raise "unsupported Styxnamed projection message";
}


# EN: Compare exact numeric or named own slots, keeping the two Table key domains apart.
# RU: Сравнить числовые и именованные слоты, сохраняя разделение ключей Table.
sameprojectkey(node: ref Node, left, right: ref Tablekey): int
{
    if (left == nil || right == nil) {
        return left == right;
    }
    first := tableindex(node, left);
    second := tableindex(node, right);
    return first == second && (first >= big 0 || left.name == right.name);
}


# EN: Require an existing undefined own slot before binding its exact live capability.
# RU: Потребовать существующий собственный слот undefined до привязки полномочия.
projectplaceholder(node: ref Node, key: ref Tablekey): int
{
    index := tableindex(node, key);
    value: ref Value;
    if (index >= big 0) {
        for (i := 0; i < len node.slots; ++i) {
            if (node.slots[i].key == index) {
                value = node.slots[i].value;
                break;
            }
        }
    } else {
        for (i := 0; i < len node.fields; ++i) {
            if (node.fields[i].name == key.name) {
                value = node.fields[i].value;
                break;
            }
        }
    }
    if (value != nil && !tableprotected(node, key.name, index)) {
        pick item := value {
        Undefinedval =>
            return 1;
        }
    }
    return 0;
}


# EN: Resolve each incoming path to a graph identity and reject duplicate bindings.
# RU: Разрешить каждый входящий путь до узла графа и отклонить повторные привязки.
projectslots(graph: ref DataGraph, attachments: array of ref Attachment): array of Projectedslot
{
    if (len attachments > Maxvector) {
        raise "too many Styxnamed projection attachments";
    }
    slots := array[len attachments] of Projectedslot;
    for (i := 0; i < len attachments; ++i) {
        slot := attachments[i];
        if (slot == nil || len slot.keys == 0 || len slot.keys > Pathkeys) {
            raise "invalid Styxnamed projection selector";
        }
        for (j := 0; j < len slot.keys; ++j) {
            key := slot.keys[j];
            if (key == nil || (key.kind != Indexkey && key.kind != Namekey)) {
                raise "invalid Styxnamed projection key";
            }
        }
        node := pathnode(graph, tablewalk(graph, slot.keys, len slot.keys-1));
        key := slot.keys[len slot.keys-1];
        if (!projectplaceholder(node, key)) {
            raise "Styxnamed projected attachment has no placeholder";
        }
        for (j = 0; j < i; ++j) {
            existing := slots[j];
            if (existing.node == node && sameprojectkey(node, existing.key, key)) {
                raise "duplicate Styxnamed projected slot";
            }
        }
        slots[i] = Projectedslot(node, ref Tablekey(key.kind, key.name, key.index), slot);
    }
    return slots;
}


# EN: Walk only the requested path. An alias or cycle reaches the same slot identity.
# RU: Пройти только запрошенный путь. Алиас или цикл приводит к тому же слоту.
projectslot(shape: ref Projection, keys: array of ref Tablekey): (ref Attachment, int)
{
    if (!len shape.slots) {
        return (nil, 0);
    }
    if (shape.graph == nil) {
        return (shape.slots[0].attachment, 0);
    }
    value := shape.graph.root;
    for (i := 0; i < len keys; ++i) {
        node := pathnode(shape.graph, value);
        key := keys[i];
        for (j := 0; j < len shape.slots; ++j) {
            slot := shape.slots[j];
            if (slot.node == node && sameprojectkey(node, slot.key, key)) {
                return (slot.attachment, i+1);
            }
        }
        value = readslot(node, key.name, tableindex(node, key));
    }
    return (nil, 0);
}


# EN: Join a shared cell's own immutable path with the projected descendant.
# RU: Соединить собственный неизменяемый путь ячейки с дочерним путём проекции.
projectioncell(cell: ref Cell, suffix: array of ref Tablekey): ref Table
{
    prefix := refkeys(cell.payload(), 1);
    count := len prefix;
    if (len suffix > Pathkeys-count) {
        raise "Styxnamed projection path is too deep";
    }
    keys := array[count+len suffix] of ref Tablekey;
    keys[:] = prefix;
    keys[count:] = suffix;
    return ref Table(cell, keys, nil);
}


# EN: Route to the deepest live prefix, or keep a borrowed snapshot view.
# RU: Выбрать самый глубокий живой префикс либо сохранить просмотр снимка.
projectionroute(table: ref Table): (ref Table, ref Styxmodref->Cell)
{
    shape := table.projection;
    if (shape == nil) {
        return (table, nil);
    }
    if (shape.closed) {
        raise "closed Styxnamed projection";
    }
    (found, length) := projectslot(shape, table.keys);
    if (found == nil) {
        return (table, nil);
    }
    pick slot := found {
    Shared =>
        if (slot.cell == nil) {
            raise "missing Styxnamed shared attachment";
        }
        return (projectioncell(slot.cell, table.keys[length:]), nil);
    Modref =>
        if (slot.reference == nil || len table.keys != length) {
            raise "invalid path through Styxnamed scalar attachment";
        }
        return (nil, slot.reference);
    }
    raise "invalid Styxnamed attachment";
}


# EN: Read a copied projection subtree or its portable scalar.
# RU: Прочитать скопированное поддерево проекции или его переносимый скаляр.
projectionvalue(table: ref Table): ref Value
{
    v := codec();
    graph := table.projection.graph;
    if (graph != nil) {
        selected := tablewalk(graph, table.keys, len table.keys);
        pick item := selected {
        Link =>
            return v->build(ref DataGraph(selected, graph.nodes));
        }
        return v->decode(v->encode(selected));
    }
    return tablevalue(v, v->encode(table.projection.snapshot), table.keys);
}


# EN: Box an exact module value, using decimal text for an out-of-range binary64 integer.
# RU: Упаковать точное значение модуля с десятичной строкой для широкого целого.
boxexport(source: ref Styxmodref->Cell): ref Value
{
    refs := refcodec();
    Cell: import refs;
    cell: ref Cell = source;
    case cell.kind {
    Styxmodref->Int =>
        return ref Value.Numeric(real cell.read());
    Styxmodref->Big =>
        return bigvalue(cell.readbig());
    Styxmodref->String =>
        text := cell.readstring();
        if (text == nil) {
            return ref Value.Nullval(0);
        }
        return codec()->text(text);
    }
    raise "unknown Styxnamed projection scalar";
}


# EN: Keep large signed integers exact in a boxed or ordinary shared Table slot.
# RU: Сохранить широкие знаковые целые точно в упакованном или общем слоте Table.
bigvalue(number: big): ref Value
{
    if (number >= big -9007199254740991 && number <= big 9007199254740991) {
        return ref Value.Numeric(real number);
    }
    return codec()->text(string number);
}


# EN: Convert an exact Number or a canonical decimal string to a signed big.
# RU: Преобразовать точное число или каноническую десятичную строку в знаковый big.
valuebig(value: ref Value): big
{
    if (value == nil) {
        raise "missing Styxnamed Table big value";
    }
    pick scalar := value {
    Numeric =>
        number := scalar.value;
        if (number >= real -9223372036854775808.0 && number < real 9223372036854775808.0) {
            integer := big number;
            if (real integer == number) {
                return integer;
            }
        }
    Textual =>
        text := pathname(scalar.bytes);
        integer := big text;
        if (string integer == text) {
            return integer;
        }
    }
    raise "Styxnamed Table value is not an exact big";
}


# EN: Replace a boxed live scalar using the original descriptor's kind and mode.
# RU: Заменить упакованный живой скаляр с типом и режимом исходного дескриптора.
writeexport(target: ref Styxmodref->Cell, value: ref Value)
{
    refs := refcodec();
    Cell: import refs;
    cell: ref Cell = target;
    if (value == nil) {
        raise "missing Styxnamed projection value";
    }
    case cell.kind {
    Styxmodref->Int =>
        pick integer := value {
        Numeric =>
            number := integer.value;
            if (number >= Minint && number <= Maxint && real int number == number) {
                cell.write(int number);
                return;
            }
        }
    Styxmodref->Big =>
        cell.writebig(valuebig(value));
        return;
    Styxmodref->String =>
        pick text := value {
        Textual =>
            cell.writestring(pathname(text.bytes));
            return;
        Nullval =>
            cell.writestring(nil);
            return;
        }
    }
    raise "wrong value type for Styxnamed projection scalar";
}
