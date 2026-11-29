# Copyright (c) 2026 bhgv
# EN: Build named projections and own their scalar publications as a group.
# RU: Собирать именованные проекции и владеть скалярными публикациями группой.

GroupMax: con 64; # Maximum number of scalar leaf paths in a named structure.


# EN: Allocate ownership slots before making the first publication.
# RU: Выделить слоты владения до первой публикации.
newgroup(prefix: string, writable, count: int): ref Group
{
    if (len prefix < 2 || prefix[0] != '/' ||
        (writable != 0 && writable != 1) || count < 0 || count > GroupMax) {
        raise "invalid Styxfield group";
    }
    return ref Group(array[count] of ref Field, nil);
}


# EN: Withdraw every installed leaf and discard the local message.
# RU: Снять каждое установленное поле и отбросить локальное сообщение.
Group.close(group: self ref Group)
{
    group.message = nil;
    for (i := 0; i < len group.fields; ++i) {
        field := group.fields[i];
        if (field != nil) {
            field.close();
            group.fields[i] = nil;
        }
    }
}


# EN: Build one Object or Array shape whose existing slots are exact module refs.
# RU: Собрать один Object или Array, чьи собственные слоты содержат точные ссылки.
groupmessage(group: ref Group, names: array of string): ref Styxnamed->Message
{
    v := load Styxvalue Styxvalue->PATH;
    named: Styxnamed;
    Message, Attachment, Tablekey: import named;
    DataGraph, Field, Node, Slot, Value: import v;
    if (v == nil) {
        raise "cannot load Styxvalue for a field projection";
    }
    v->init();
    count := len group.fields;
    kind := Styxvalue->Objectkind;
    length := big 0;
    properties: array of Field;
    elements: array of Slot;
    if (names == nil) {
        kind = Styxvalue->Arraykind;
        length = big count;
        elements = array[count] of Slot;
    } else {
        properties = array[count] of Field;
    }
    holes := ref Value.Undefinedval(0);
    bindings := array[count] of ref Attachment;
    for (i := 0; i < count; ++i) {
        key: ref Tablekey;
        if (names == nil) {
            elements[i] = Slot(big i, holes);
            key = ref Tablekey(Styxnamed->NumericKey, nil, big i);
        } else {
            for (j := 0; j < i; ++j) {
                if (names[j] == names[i]) {
                    raise "duplicate native record field";
                }
            }
            properties[i] = Field(names[i], holes);
            key = ref Tablekey(Styxnamed->TextKey, names[i], big 0);
        }
        bindings[i] = ref Attachment.Modref(array[] of {key}, group.fields[i].reference);
    }
    graph := v->build(ref DataGraph(ref Value.Link(0),
        array[] of {ref Node(kind, length, properties, elements)}));
    if (!count) {
        return ref Message.Data(graph);
    }
    return ref Message.Structure(graph, bindings);
}


# EN: Issue each generated scalar accessor against the original ref ADT.
# RU: Опубликовать каждый сгенерированный аксессор для исходного ref ADT.
publishrecord[T](prefix: string, writable: int, owner: T,
    ints: list of (string, ref fn(owner: T, operation, value: int): (int, int)),
    bigs: list of (string, ref fn(owner: T, operation: int, value: big): (int, big)),
    strings: list of (string, ref fn(owner: T, operation: int, value: string): (int, string)),
        intarrays: list of (string, ref fn(owner: T): (int, array of int)),
        bigarrays: list of (string, ref fn(owner: T): (int, array of big)),
        stringarrays: list of (string, ref fn(owner: T): (int, array of string))): ref Group
{
    count := len ints + len bigs + len strings + len intarrays + len bigarrays + len stringarrays;
    if (owner == nil || count < 1 || count > GroupMax) {
        raise "invalid native record owner or fields";
    }
    group := newgroup(prefix, writable, GroupMax);
    root := ref Projection(nil, -1, nil, nil);
    {
        used := 0;
        for (; ints != nil; ints = tl ints) {
            (name, access) := hd ints;
            leaf := projectionpath(root, name);
            leaf.field = publishint(prefix+"-"+name, writable, owner, access);
            group.fields[used++] = leaf.field;
        }
        for (; bigs != nil; bigs = tl bigs) {
            (name, access) := hd bigs;
            leaf := projectionpath(root, name);
            leaf.field = publishbigref(prefix+"-"+name, writable, (owner, access));
            group.fields[used++] = leaf.field;
        }
        for (; strings != nil; strings = tl strings) {
            (name, access) := hd strings;
            leaf := projectionpath(root, name);
            leaf.field = publishstringref(prefix+"-"+name, writable, (owner, access));
            group.fields[used++] = leaf.field;
        }
        for (; intarrays != nil; intarrays = tl intarrays) {
            (name, access) := hd intarrays;
            (ok, items) := access(owner);
            branch := recordarray(root, name, ok, len items, GroupMax-used);
            used = recordints(group, branch, prefix+"-"+name, writable, used, items);
        }
        for (; bigarrays != nil; bigarrays = tl bigarrays) {
            (name, access) := hd bigarrays;
            (ok, items) := access(owner);
            branch := recordarray(root, name, ok, len items, GroupMax-used);
            used = recordbigs(group, branch, prefix+"-"+name, writable, used, items);
        }
        for (; stringarrays != nil; stringarrays = tl stringarrays) {
            (name, access) := hd stringarrays;
            (ok, items) := access(owner);
            branch := recordarray(root, name, ok, len items, GroupMax-used);
            used = recordstrings(group, branch, prefix+"-"+name, writable, used, items);
        }
        group.message = projectionmessage(root, used);
        group.fields = group.fields[:used];
        return group;
    } exception e {
    "*" =>
        group.close();
        raise e;
    }
}
