# Copyright (c) 2026 bhgv
# EN: Transfer counted live member paths over the real named channel.
# RU: Передать живые пути с длиной через настоящий именованный канал.


# EN: Coordinate reads and edits through AS and Limbo leases; own all local leases.
# RU: Согласовать чтение и правки из AS и Limbo. Локальные аренды принадлежат функции.
pathrefexchange(port: ref RecordPort)
{
    leaf := ref Node(Styxvalue->Arraykind, big 2, nil, array[] of {
        Styxvalue->Slot(big 0, ref Value.Numeric(real 11)),
        Styxvalue->Slot(big 1, ref Value.Numeric(real 22))
    }, nil);
    model := ref Node(Styxvalue->Objectkind, big 0,
        array[] of {Styxvalue->Field("items", ref Value.Link(1))}, nil, nil);
    root := named->shareval(v->build(ref DataGraph(ref Value.Link(0), array[] of {model, leaf})));
    port.send(wire_message(root.payload()));
    port.send(wire_message(v->encode(ref Value.Numeric(real 1))));
    descriptor := wire_body(port.recv(Styxnamed->RawRecords)); # Attach before the next operation releases the transfer pin.
    chosen := named->adopt(descriptor);
    checkmixednumber(chosen.getval(), real 22);
    cell := root.view();
    if (int cell["items"][1] != 22) {
        raise "indexed view did not read the FlashVM path";
    }
    cell.items[1] = "from Limbo";
    prefix := root.at(array[] of {"items"});
    growth := prefix.at(array[] of {"8"}); # The selected hole can be read or later created.
    prefix.close(); # Growth has its own lease and full path.
    root.close(); # The indexed view owns a separate lease.
    items := array[2] of ref Field;
    items[0] = ref Field.Shared(chosen);
    items[1] = ref Field.Shared(growth);
    port.send(ref RecordMessage.Typed(ref Message.Mixed(items)));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("from Limbo,undefined")))) {
        raise "FlashVM did not see Limbo's selected value and hole";
    }
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), descriptor) || !equal(chosen.get(), v->encode(v->text("from Flash")))) {
        raise "forwarding or writing a projected slot differed";
    }
    checkmixednumber(growth.getval(), real 77);
    (snap, outer) := container(wire_body(port.recv(Styxnamed->RawRecords)));
    inner := linkednode(snap, outer.slots[0].value);
    if (!equal(v->encode(inner.slots[0].value), v->encode(v->text("from Flash")))) {
        raise "snapshot did not sample the projected slot";
    }
    slotnumber(inner, big 1, real 77);
    checkreturnedpaths(typed_message(port.recv()), chosen, growth);
    port.send(wire_message(chosen.payload()));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("99,from Flash,77")))) {
        raise "replacing the AS root binding reached the shared member";
    }
    replacement := ref Node(Styxvalue->Arraykind, big 1, nil,
        array[] of {Styxvalue->Slot(big 0, ref Value.Numeric(real 40))}, nil);
    chosen.setval(v->build(ref DataGraph(ref Value.Link(0), array[] of {replacement})));
    port.send(wire_message(v->encode(ref Value.Logical(1))));
    checkmixednumber(v->decode(wire_body(port.recv(Styxnamed->RawRecords))), real 41);
    (sample, readback) := container(chosen.get());
    slotnumber(readback, big 0, real 41);
    chosen.close();
    growth.close();
    if (int cell.items[1][0] != 41) {
        raise "saved Limbo view did not observe the FlashVM write";
    }
    cell.close();
}


# EN: Verify both forwarded path descriptors and drop the temporary typed leases.
# RU: Проверить оба пересланных дескриптора и закрыть временные типизированные аренды.
checkreturnedpaths(message: ref Message, first, second: ref Cell)
{
    pick mixed := message {
    Mixed =>
        if (len mixed.items == 3) {
            pick copied := mixed.items[0] {
            Data =>
                checkmixednumber(copied.val, real 73);
            * =>
                raise "expected a copied mixed field";
            }
            checkreturnedpath(mixed.items[1], first);
            checkreturnedpath(mixed.items[2], second);
            return;
        }
    }
    raise "expected a mixed AS path frame";
}


# EN: Compare the attached field's exact descriptor to the borrowed reference.
# RU: Сверить точный дескриптор принятого поля с заимствованной ссылкой.
checkreturnedpath(field: ref Field, original: ref Cell)
{
    pick live := field {
    Shared =>
        if (equal(live.cell.payload(), original.payload())) {
            live.cell.close();
            return;
        }
    }
    raise "mixed path changed during forwarding";
}
