# Copyright (c) 2026 bhgv
# EN: Share counted paths and operate on portable own members of sampled cell graphs.
# RU: Передавать пути с длиной и обращаться к собственным членам графов ячеек.

Maxarrayindex: con big 2147483646; # Largest growing Array index in this profile.
Maxindex: con big 4294967294; # Largest canonical numeric Object index.
Graphnodes: con 4096; # Maximum FVMG graph node count.
Pathattempts: con 8; # Maximum number of attempts after definite conflicts.


# EN: Get an independent editable graph from a borrowed value frame.
# RU: Получить независимый редактируемый граф из заимствованного кадра.
pathgraph(v: Styxvalue, frame: array of byte): ref DataGraph
{
    raw := v->decode(frame);
    pick graph := raw {
    Graph =>
        decoded := v->inspect(graph.bytes);
        if (decoded != nil) {
            return decoded;
        }
    }
    raise "named reference path requires a data graph";
}


# EN: Resolve a node link at one step. Allow Object and undecorated Array nodes.
# RU: Разрешить ссылку шага. Допустимы Object и Array без именованных полей.
pathnode(graph: ref DataGraph, value: ref Value): ref Node
{
    pick link := value {
    Link =>
        node := graph.nodes[link.index];
        if (node.kind == Styxvalue->Tablekind || node.kind == Styxvalue->Objectkind || (node.kind == Styxvalue->Arraykind &&
            !len node.fields && node.length <= Maxarrayindex + big 1)) {
            return node;
        }
    }
    raise "named reference path no longer selects a container";
}


# EN: Decode a counted UTF-8 key byte for byte before using Limbo field names.
# RU: Декодировать ключ UTF-8 побайтно перед обращением к именам Limbo.
pathname(bytes: array of byte): string
{
    text := string bytes;
    encoded := array of byte text;
    if (len encoded != len bytes) {
        raise "unsupported named reference key";
    }
    for (i := 0; i < len bytes; ++i) {
        if (encoded[i] != bytes[i]) {
            raise "unsupported named reference key";
        }
    }
    return text;
}


# EN: Parse a canonical numeric key, or return -1 for a name.
# RU: Разобрать канонический числовой ключ либо вернуть -1 для имени.
pathindex(name: string): big
{
    if (!len name || (len name > 1 && name[0] == '0')) {
        return big -1;
    }
    index := big 0;
    for (i := 0; i < len name; ++i) {
        if (name[i] < '0' || name[i] > '9') {
            return big -1;
        }
        index = index*big 10 + big (name[i]-'0');
        if (index > Maxindex) {
            return big -1;
        }
    }
    return index;
}


# EN: Read an already resolved numeric slot or string field in the current graph.
# RU: Прочитать разрешённую числовую запись или строковое поле текущего графа.
readslot(node: ref Node, name: string, index: big): ref Value
{
    if (index >= big 0) {
        for (i := 0; i < len node.slots; ++i) {
            if (node.slots[i].key == index) {
                return node.slots[i].value;
            }
        }
    } else {
        if (node.kind == Styxvalue->Arraykind && name == "length") {
            return ref Value.Numeric(real node.length);
        }
        for (i := 0; i < len node.fields; ++i) {
            if (node.fields[i].name == name) {
                return node.fields[i].value;
            }
        }
    }
    return ref Value.Undefinedval(0);
}


# EN: Add offset to links in an independent imported graph atom.
# RU: Прибавить offset к ссылкам независимого импортируемого значения.
shiftlink(value: ref Value, offset: int)
{
    pick edge := value {
    Link =>
        edge.index += offset;
    }
}


# EN: Append an independent imported graph, or use a copied scalar directly.
# RU: Присоединить независимый импортируемый граф либо взять скалярную копию.
pathvalue(v: Styxvalue, graph: ref DataGraph, frame: array of byte): ref Value
{
    value := v->decode(frame);
    pick snapshot := value {
    Graph =>
        addition := v->inspect(snapshot.bytes);
        if (addition == nil || len graph.nodes > Graphnodes-len addition.nodes) {
            raise "named reference replacement graph is unsupported";
        }
        offset := len graph.nodes;
        combined := array[offset+len addition.nodes] of ref Node;
        combined[0:] = graph.nodes;
        combined[offset:] = addition.nodes;
        for (i := 0; i < len addition.nodes; ++i) {
            node := addition.nodes[i];
            if (node != nil) {
                for (j := 0; j < len node.fields; ++j) {
                    shiftlink(node.fields[j].value, offset);
                }
                for (j = 0; j < len node.slots; ++j) {
                    shiftlink(node.slots[j].value, offset);
                }
            }
        }
        shiftlink(addition.root, offset);
        graph.nodes = combined;
        return addition.root;
    }
    return value;
}


# EN: Commit one local data mutation with the key domain chosen by the caller.
# RU: Выполнить локальную правку в пространстве ключей, выбранном вызывающим.
writeslot(node: ref Node, name: string, index: big, value: ref Value)
{
    if (tableprotected(node, name, index)) {
        raise "Styxnamed Table slot is read-only";
    }
    if (node.kind == Styxvalue->Arraykind && (index < big 0 || index > Maxarrayindex)) {
        raise "invalid named reference Array assignment";
    }
    if (node.kind != Styxvalue->Tablekind && (name == "__proto__" || name == "__constructor__")) {
        raise "reserved named reference field";
    }
    if (index >= big 0) {
        for (i := 0; i < len node.slots; ++i) {
            if (node.slots[i].key == index) {
                node.slots[i].value = value;
                return;
            }
        }
        slots := array[len node.slots+1] of Slot;
        slots[0:] = node.slots;
        slots[len slots-1] = Slot(index, value);
        node.slots = slots;
        if (node.kind == Styxvalue->Arraykind && node.length <= index) {
            node.length = index + big 1;
        }
        return;
    }
    for (j := 0; j < len node.fields; ++j) {
        if (node.fields[j].name == name) {
            node.fields[j].value = value;
            return;
        }
    }
    fields := array[len node.fields+1] of Styxvalue->Field;
    fields[0:] = node.fields;
    fields[len fields-1] = Styxvalue->Field(name, value);
    node.fields = fields;
}
