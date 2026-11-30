# Copyright (c) 2026 bhgv
# EN: Exchange two live aliases that differ only in the terminal key domain.
# RU: Обменяться двумя живыми ссылками с одинаковым написанием ключей разных типов.


# EN: Build a hybrid node nested in an Object, then verify both round trips.
# RU: Собрать гибридный узел внутри Object и проверить два обхода канала.
typedpathexchange(port: ref RecordPort)
{
    object := ref Node(Styxvalue->Objectkind, big 0,
        array[] of {Styxvalue->Field("items", ref Value.Link(1))}, nil, nil);
    hybrid := ref Node(Styxvalue->Tablekind, big 0,
        array[] of {Styxvalue->Field("2", v->text("named"))},
        array[] of {Styxvalue->Slot(big 2, ref Value.Numeric(real 7))}, nil);
    root := named->shareval(v->build(ref DataGraph(ref Value.Link(0), array[] of {object, hybrid})));
    cell := root.view();
    root.close();

    selectorcalls = 0;
    numeric := ref cell[tablekey()][2]; # The computed selector runs once at capture.
    if (selectorcalls != 1) {
        raise "capture evaluated its selector more than once";
    }
    name := cell.items["2"].capture(); # Explicit spelling of the equivalent capture call.
    cell.close(); # Captured paths own leases independent of the selector.
    entries := array[2] of ref Field;
    entries[0] = ref Field.Shared(numeric);
    entries[1] = ref Field.Shared(name);
    port.send(ref RecordMessage.Typed(ref Message.Mixed(entries)));

    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("7,named")))) {
        raise "FlashVM merged two key domains on a read";
    }
    forwarded := typed_message(port.recv());
    pick pair := forwarded {
    Mixed =>
        if (len pair.items != 2) {
            raise "FlashVM returned an unexpected number of leases";
        }
        checkreturnedpath(pair.items[0], numeric);
        checkreturnedpath(pair.items[1], name);
    * =>
        raise "FlashVM lost the mixed typed descriptor";
    }
    checkmixednumber(numeric.getval(), real 19);
    if (!equal(name.get(), v->encode(v->text("updated")))) {
        raise "FlashVM wrote a typed name into the wrong slot";
    }
    (copied, outer) := container(wire_body(port.recv(Styxnamed->RawRecords)));
    fields := linkednode(copied, outer.slots[0].value);
    slotnumber(fields, big 0, real 19);
    if (!equal(v->encode(fields.slots[1].value), v->encode(v->text("updated")))) {
        raise "FlashVM snapshot merged aliases of different keys";
    }

    port.send(wire_message(numeric.payload())); # Deliver an independent AS root alias.

    # A view of a received descriptor keeps its index domain, including on writes.
    selected := numeric.view();
    selected.putint(29);
    selected.close();
    name.setval(v->text("Limbo"));
    port.send(wire_message(v->encode(ref Value.Logical(1))));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("29,Limbo,99")))) {
        raise "FlashVM did not see revised aliases after local root reassignment";
    }
    numeric.close();
    name.close();
}
