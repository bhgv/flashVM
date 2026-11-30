# Copyright (c) 2026 bhgv
# EN: Verify whole live hybrid tables published by either mounted VM.
# RU: Проверить целые живые гибридные таблицы от обеих подключённых ВМ.


# EN: Build a shared root and nested hybrid node with separate key domains and a cycle.
# RU: Собрать общий корень и вложенную гибридную таблицу с разными типами ключей и циклом.
hybridmodel(): ref Value
{
    root := ref Node(Styxvalue->Tablekind, big 0, array[] of {
        Styxvalue->Field("2", v->text("named")),
        Styxvalue->Field("nested", ref Value.Link(1))
    }, array[] of {Styxvalue->Slot(big 2, ref Value.Numeric(real 7))}, nil);
    nested := ref Node(Styxvalue->Tablekind, big 0, array[] of {
        Styxvalue->Field("2", v->text("inside")),
        Styxvalue->Field("root", ref Value.Link(0))
    }, array[] of {Styxvalue->Slot(big 2, ref Value.Numeric(real 8))}, nil);
    return v->build(ref DataGraph(ref Value.Link(0), array[] of {root, nested}));
}


# EN: Match the AS-captured descriptors to paths independently captured in Limbo.
# RU: Сверить дескрипторы AS с путями, независимо захваченными в Limbo.
checkhybridpaths(message: ref Message, cell: ref Table)
{
    rootindex := ref cell[2];
    rootname := ref cell["2"];
    childindex := ref cell.nested[2];
    childname := ref cell.nested["2"];
    pick vector := message {
    Mixed =>
        if (len vector.items != 4) {
            raise "FlashVM returned the wrong number of hybrid member paths";
        }
        checkreturnedpath(vector.items[0], rootindex);
        checkreturnedpath(vector.items[1], rootname);
        checkreturnedpath(vector.items[2], childindex);
        checkreturnedpath(vector.items[3], childname);
    * =>
        raise "expected mixed hybrid member paths from FlashVM";
    }
    rootindex.close();
    rootname.close();
    childindex.close();
    childname.close();
}


# EN: Check root and nested access, then attach the hybrid table published by AS.
# RU: Проверить доступ к корню и вложенной таблице, затем подключить таблицу от AS.
hybridviewexchange(port: ref RecordPort)
{
    root := named->shareval(hybridmodel());
    cell := root.view();
    port.send(wire_message(root.payload())); # Give FlashVM the whole live table and its cell token.
    root.close(); # The FlashVM binding and Limbo view hold the root independently.
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("7,named,8,inside")))) {
        raise "shared hybrid lookup did not distinguish the keys";
    }
    port.send(wire_message(v->encode(ref Value.Numeric(real 2)))); # Supply the computed capture key.
    checkhybridpaths(typed_message(port.recv()), cell);
    if (int cell[2] != 19 || string cell["2"] != "Flash" ||
        int cell.nested[2] != 23 || string cell.nested["2"] != "child" ||
        int cell[big 4294967294] != 91 || string cell["4294967294"] != "wide") {
        raise "shared hybrid assignment changed the wrong storage";
    }
    (sample, outer) := container(wire_body(port.recv(Styxnamed->RawRecords)));
    copies := linkednode(sample, outer.slots[0].value);
    slotnumber(copies, big 0, real 19);
    if (!equal(v->encode(copies.slots[1].value), v->encode(v->text("Flash")))) {
        raise "copied local aliases merged the hybrid keys";
    }
    copied := wire_body(port.recv(Styxnamed->RawRecords));
    if (!equal(copied, v->encode(cell.val()))) {
        raise "by-value transfer of the live hybrid lost own data or its cycle";
    }
    cell[2] = 29;
    # Replace the whole nested node before AS uses its saved path again.
    replacement := ref Node(Styxvalue->Tablekind, big 0,
        array[] of {Styxvalue->Field("2", v->text("Limbo"))},
        array[] of {Styxvalue->Slot(big 2, ref Value.Numeric(real 24))}, nil);
    cell.nested.putval(v->build(ref DataGraph(ref Value.Link(0), array[] of {replacement})));
    port.send(wire_message(copied)); # The copied graph still has the earlier values.
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("29,Limbo,19,child,109")))) {
        raise "live and copied hybrid tables did not diverge";
    }
    if (int cell.nested[2] != 31 || string cell["2"] != "retained") {
        raise "saved view did not survive reassignment of the AS root binding";
    }
    cell.close();

    source := named->adopt(wire_body(port.recv(Styxnamed->RawRecords)));
    peer := source.view();
    source.close();
    if (int peer[2] != 73 || string peer["2"] != "AS origin") {
        raise "FlashVM publication of a whole hybrid lost a key";
    }
    peer[2] = 81;
    peer["2"] = "Dis update";
    port.send(wire_message(v->encode(ref Value.Logical(1))));
    if (!equal(wire_body(port.recv(Styxnamed->RawRecords)), v->encode(v->text("81,Dis update"))) || int peer[2] != 83) {
        raise "FlashVM publisher did not retain live access to its own hybrid";
    }
    peer.close();
}
