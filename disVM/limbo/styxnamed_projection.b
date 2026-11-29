# Copyright (c) 2026 bhgv
# EN: Walk structured messages as ordinary Limbo Tables with typed live leaves.
# RU: Обходить структурированные сообщения как Table Limbo с живыми типизированными листьями.


# EN/RU: See styxnamed.m. / См. styxnamed.m.
project(message: ref Message): ref Table
{
    if (message == nil) {
        raise "missing Styxnamed projection message";
    }
    pick item := message {
    Data =>
        return ref Table(nil, nil, ref Projection(item.value, nil, 0));
    Shared =>
        if (item.cell == nil) {
            raise "missing Styxnamed projection cell";
        }
        return item.cell.view();
    Modref =>
        if (item.reference == nil) {
            raise "missing Styxnamed projected export";
        }
        slots := array[1] of ref Attachment;
        slots[0] = ref Attachment.Modref(nil, item.reference);
        return ref Table(nil, nil, ref Projection(nil, slots, 0));
    Structure =>
        return ref Table(nil, nil, ref Projection(item.snapshot, item.attachments, 0));
    }
    raise "unsupported Styxnamed projection message";
}


# EN: Compare exact key domains while locating a live prefix.
# RU: Сравнить точные типы ключей при поиске живого префикса.
projectionprefix(prefix, keys: array of ref Tablekey): int
{
    if (len prefix > len keys) {
        return 0;
    }
    for (i := 0; i < len prefix; ++i) {
        first := prefix[i];
        second := keys[i];
        if (first == nil || second == nil || first.kind != second.kind ||
            (first.kind == Indexkey && first.index != second.index) ||
            (first.kind == Namekey && first.name != second.name)) {
            return 0;
        }
    }
    return 1;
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
    found: ref Attachment;
    length := -1;
    for (i := 0; i < len shape.attachments; ++i) {
        slot := shape.attachments[i];
        if (slot != nil && len slot.keys > length && projectionprefix(slot.keys, table.keys)) {
            found = slot;
            length = len slot.keys;
        }
    }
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
    value := table.projection.snapshot;
    v := codec();
    return tablevalue(v, v->encode(value), table.keys);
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
