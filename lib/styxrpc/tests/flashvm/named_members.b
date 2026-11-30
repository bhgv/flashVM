# Copyright (c) 2026 bhgv
# EN: Edit a FlashVM Array with a versioned sample and host an Object for FlashVM.
# RU: Изменять Array FlashVM через снимок с ревизией и дать FlashVM объект Object.


# EN: Inspect the checked frame and return its graph and selected own data node.
# RU: Проверить кадр и вернуть граф и корневой узел собственных данных.
container(frame: array of byte): (ref DataGraph, ref Node)
{
    value := v->decode(frame);
    pick snap := value {
    Graph =>
        graph := v->inspect(snap.bytes);
        if (graph != nil) {
            pick root := graph.root {
            Link =>
                return (graph, graph.nodes[root.index]);
            }
        }
    }
    raise "expected a named container graph";
}


# EN: Force a conflict, edit a different slot with the fresh revision, and verify
# writes from both VMs. The caller keeps port open; this function closes its cells.
# RU: Вызвать конфликт, изменить другой элемент со свежей ревизией и проверить
# записи обеих VM. port остаётся открыт, аренды закрывает функция.
memberexchange(port: ref RecordPort)
{
    cell := named->adopt(wire_body(port.recv(Styxnamed->RawRecords))); # Keep FlashVM's exact Array cell.
    (stale, frame) := cell.sample(); # Hold the version preceding FlashVM's edit.
    pulse := v->encode(ref Value.Logical(1)); # Signal that FlashVM can write.
    port.send(wire_message(pulse));
    checkmixednumber(v->decode(wire_body(port.recv(Styxnamed->RawRecords))), real 31); # FlashVM finished its update.
    if (cell.commit(stale, frame)) {
        raise "stale revision overwrote an independent array edit";
    }
    (revision, latest) := cell.sample(); # The failed commit leaves this value intact.
    (graph, node) := container(latest);
    if (node.kind != Styxvalue->Arraykind || node.length != big 3 || len node.slots != 3) {
        raise "wrong initial shared Array";
    }
    for (i := 0; i < len node.slots; ++i) {
        if (node.slots[i].key == big 0) {
            node.slots[i].value = ref Value.Numeric(real 11);
        }
        if (node.slots[i].key == big 2) {
            checkmixednumber(node.slots[i].value, real 31);
        }
    }
    if (!cell.commit(revision, v->encode(v->build(graph)))) {
        raise "fresh array revision unexpectedly conflicted";
    }
    port.send(wire_message(cell.payload())); # Return a lease to the same Array.
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("11,99,77,9"))) ||
        !equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(ref Value.Undefinedval(0)))) {
        raise "FlashVM did not observe live indices, a hole or the length";
    }
    copied := wire_body(port.recv(Styxnamed->RawRecords)); # A normal send yields a snapshot of all three changes.
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("6,99"))) || !equal(cell.get(), copied)) {
        raise "copy or local rebinding changed the shared Array";
    }
    (arraygraph, arraynode) := container(copied);
    if (arraynode.length != big 9 || len arraynode.slots != 4) {
        raise "AS indexed assignment lost the sparse layout";
    }
    cell.close();

    localconfig := named->adopt(wire_body(port.recv(Styxnamed->RawRecords))); # Attach to an Object built in AS.
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("ready")))) {
        raise "the initialized ActionScript Object did not expose its own field";
    }
    (asrev, asframe) := localconfig.sample();
    (asgraph, asnode) := container(asframe);
    if (asnode.kind != Styxvalue->Objectkind || len asnode.fields != 1 || asnode.fields[0].name != "name") {
        raise "expected a named Object built by ActionScript";
    }
    asnode.fields[0].value = v->text("changed by Limbo");
    if (!localconfig.commit(asrev, v->encode(v->build(asgraph)))) {
        raise "fresh Object revision conflicted";
    }
    port.send(wire_message(pulse));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("changed by Limbo")))) {
        raise "AS source Object did not observe the Limbo edit";
    }
    localconfig.close();

    # This cell begins in Limbo with a single named field.
    initial := ref Node(Styxvalue->Objectkind, big 0,
        array[] of {Styxvalue->Field("name", v->text("Limbo"))}, nil, nil);
    config := named->shareval(v->build(ref DataGraph(ref Value.Link(0), array[] of {initial})));
    port.send(wire_message(config.payload()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("Limbo,FlashVM,2")))) {
        raise "FlashVM did not read and update the named fields";
    }
    (recordgraph, record) := container(config.get());
    if (len record.fields != 2 || record.fields[0].name != "name" || record.fields[1].name != "count" ||
        !equal(v->encode(record.fields[0].value), v->encode(v->text("FlashVM")))) {
        raise "named field write did not reach Limbo's cell";
    }
    checkmixednumber(record.fields[1].value, real 2);
    config.close();
}
