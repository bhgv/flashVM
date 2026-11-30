# Copyright (c) 2026 bhgv
# EN: Publish and inspect nested own-data graphs with regular Limbo named cells.
# RU: Публиковать и проверять вложенные графы данных через обычные ячейки Limbo.


# EN: Return the borrowed linked child at slot or raise if the graph lacks that edge.
# RU: Вернуть заимствованного потомка слота либо сообщить об отсутствии ребра.
linkednode(graph: ref DataGraph, value: ref Value): ref Node
{
    pick edge := value {
    Link =>
        return graph.nodes[edge.index];
    }
    raise "expected a graph link";
}


# EN: Check the selected existing index on the borrowed data node.
# RU: Проверить существующий индекс заимствованного узла данных.
slotnumber(node: ref Node, key: big, expected: real)
{
    for (i := 0; i < len node.slots; ++i) {
        if (node.slots[i].key == key) {
            checkmixednumber(node.slots[i].value, expected);
            return;
        }
    }
    raise "expected array slot";
}


# EN: Exercise peer writes, a self-cycle, cross-cell copying and local rebinding.
# RU: Проверить запись соседа, цикл, копирование между ячейками и смену привязки.
nestedmemberexchange(port: ref RecordPort)
{
    items := ref Node(Styxvalue->Arraykind, big 3, nil, array[] of {
        Styxvalue->Slot(big 0, ref Value.Numeric(real 10)),
        Styxvalue->Slot(big 2, ref Value.Numeric(real 30))
    }, nil);
    model := ref Node(Styxvalue->Objectkind, big 0, array[] of {
        Styxvalue->Field("items", ref Value.Link(1)),
        Styxvalue->Field("alias", ref Value.Link(1))
    }, nil, nil);
    incoming := ref DataGraph(ref Value.Link(0), array[] of {model, items});
    shared := named->shareval(v->build(incoming));

    donor := ref Node(Styxvalue->Arraykind, big 2, nil, array[] of {
        Styxvalue->Slot(big 0, ref Value.Numeric(real 41)),
        Styxvalue->Slot(big 1, ref Value.Numeric(real 42))
    }, nil);
    independent := named->shareval(v->build(ref DataGraph(ref Value.Link(0), array[] of {donor})));
    port.send(wire_message(shared.payload()));
    port.send(wire_message(independent.payload()));
    port.send(wire_message(v->encode(ref Value.Numeric(real 2)))); # Supply the AS computed key.
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("99,77,9")))) {
        raise "nested writes or cycle read did not reach the shared graph";
    }
    (copy, copied) := container(wire_body(port.recv(Styxnamed->RawRecords)));
    if (len copy.nodes != 1 || copied.kind != Styxvalue->Arraykind || copied.length != big 9) {
        raise "a projected value send did not select just the Array subtree";
    }

    (bundle, pair) := container(wire_body(port.recv(Styxnamed->RawRecords)));
    if (len pair.slots != 2 ||
        linkednode(bundle, pair.slots[0].value) != linkednode(bundle, pair.slots[1].value)) {
        raise "embedded views lost the sampled Array identity";
    }

    (revision, frame) := shared.sample();
    (graph, root) := container(frame);
    arraynode := linkednode(graph, root.fields[0].value);
    if (arraynode != linkednode(graph, root.fields[1].value)) {
        raise "separate paths stopped addressing the same Array";
    }
    slotnumber(arraynode, big 2, real 99);
    slotnumber(arraynode, big 8, real 77);
    for (i := 0; i < len arraynode.slots; ++i) {
        case arraynode.slots[i].key {
        big 0 =>
            arraynode.slots[i].value = ref Value.Numeric(real 15);
        big 3 =>
            if (linkednode(graph, arraynode.slots[i].value) != arraynode) {
                raise "same-cell assignment lost the self-cycle";
            }
        }
    }
    if (!shared.commit(revision, v->encode(v->build(graph)))) {
        raise "peer nested edit conflicted without another writer";
    }
    port.send(wire_message(v->encode(ref Value.Logical(1))));
    checkmixednumber(v->decode(wire_body(port.recv(Styxnamed->RawRecords))), real 15);
    slotnumber(copied, big 0, real 10); # The earlier value transfer is independent.
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("41,52,44,0")))) {
        raise "saved path, cross-cell copy or root rebinding differed";
    }
    (finalgraph, finalroot) := container(shared.get());
    slotnumber(linkednode(finalgraph, finalroot.fields[0].value), big 1, real 52);
    slotnumber(linkednode(finalgraph, finalroot.fields[1].value), big 0, real 15);
    independent.close();
    shared.close();
}
