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
    strings: list of (string, ref fn(owner: T, operation: int, value: string): (int, string))): ref Group
{
    count := len ints + len bigs + len strings;
    if (owner == nil || !count) {
        raise "missing native record owner or fields";
    }
    group := newgroup(prefix, writable, count);
    names := array[count] of string;
    {
        i := 0;
        for (; ints != nil; ints = tl ints) {
            (name, access) := hd ints;
            names[i] = name;
            group.fields[i++] = publishint(prefix+"-"+name, writable, owner, access);
        }
        for (; bigs != nil; bigs = tl bigs) {
            (name, access) := hd bigs;
            names[i] = name;
            group.fields[i++] = publishbigref(prefix+"-"+name, writable, (owner, access));
        }
        for (; strings != nil; strings = tl strings) {
            (name, access) := hd strings;
            names[i] = name;
            group.fields[i++] = publishstringref(prefix+"-"+name, writable, (owner, access));
        }
        group.message = groupmessage(group, names);
        return group;
    } exception e {
    "*" =>
        group.close();
        raise e;
    }
}
