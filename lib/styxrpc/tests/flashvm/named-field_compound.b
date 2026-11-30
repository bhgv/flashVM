# Copyright (c) 2026 bhgv
# EN: Pair native scalar fields and array slots with an AS2 record and shared container.
# RU: Связать нативные поля и элементы массива с записью AS2 и общей ячейкой.

Owner: adt
{
    title: string; # Mutable native string observed through the AS property.
    total: big; # Full signed 64-bit range.
    child: ref Model; # Its selected field can be published under a child name.
    items: array of int; # The captured element stays with this original array.
};

Title: con "/mounted/native-fields.dis/.var/title"; # Exact string publication.
Total: con "/mounted/native-fields.dis/.var/total"; # Exact big publication.
Child: con "/mounted/native-fields.dis/.var/child"; # Child ADT field publication.
Item: con "/mounted/native-fields.dis/.var/item"; # Exact original array element.
indices: int; # Counts evaluations of the captured index expression.


# EN: Select one original array index once, before the array field is rebound.
# RU: Выбрать индекс один раз до присваивания нового массива полю.
indexonce(): int
{
    ++indices;
    return 2;
}


# EN: Place matching names and an array in the copied part of the message.
# The four undefined slots will receive exact leases when AS calls recv.
# RU: Поместить имена и массив в копируемую часть сообщения.
# Четыре позиции undefined получат точные ссылки при recv в AS.
nativegraph(): ref Value
{
    DataGraph, Node: import v;
    slot := ref Value.Undefinedval(0);
    root := ref Node(Styxvalue->Objectkind, big 0, array[] of {
        Styxvalue->Field("title", slot),
        Styxvalue->Field("total", slot),
        Styxvalue->Field("items", ref Value.Link(1)),
        Styxvalue->Field("child", ref Value.Link(2)),
        Styxvalue->Field("copied", v->text("fixed"))
    }, nil, nil);
    items := ref Node(Styxvalue->Arraykind, big 3, nil, array[] of {
        Styxvalue->Slot(big 0, ref Value.Numeric(real 12)),
        Styxvalue->Slot(big 2, slot)
    }, nil);
    child := ref Node(Styxvalue->Objectkind, big 0, array[] of {
        Styxvalue->Field("hits", slot)
    }, nil, nil);
    return v->build(ref DataGraph(ref Value.Link(0), array[] of {root, items, child}));
}


# EN: Send selected native fields under a named shape. Verify writes and forwarding.
# RU: Отправить нативные поля по именованной схеме. Проверить запись и пересылку.
compound(port: ref RecordPort)
{
    Attachment, Tablekey: import named;
    owner := ref Owner("fresh", big 9223372036854775807, ref Model(31, 0), array[] of {5, 6, 7});
    retained := owner.items;
    selected := ref owner.items[indexonce()];
    owner.items = array[] of {51, 61, 71};
    title := fields->publishstringref(Title, 1, ref owner.title);
    total := fields->publishbigref(Total, 1, ref owner.total);
    child := fields->publishintref(Child, 1, ref owner.child.hits);
    item := fields->publishintref(Item, 1, selected);

    text := Styxnamed->TextKey;
    number := Styxnamed->NumericKey;
    bindings := array[4] of ref Attachment;
    bindings[0] = ref Attachment.Modref(array[] of {ref Tablekey(text, "title", big 0)}, title.reference);
    bindings[1] = ref Attachment.Modref(array[] of {ref Tablekey(text, "total", big 0)}, total.reference);
    bindings[2] = ref Attachment.Modref(array[] of {
        ref Tablekey(text, "child", big 0), ref Tablekey(text, "hits", big 0)
    }, child.reference);
    bindings[3] = ref Attachment.Modref(array[] of {
        ref Tablekey(text, "items", big 0), ref Tablekey(number, nil, big 2)
    }, item.reference);
    port.send(ref RecordMessage.Typed(ref Message.Structure(nativegraph(), bindings)));
    expect(port, "fresh,9223372036854775807,7,31,fixed,12");

    owner.title = "from Limbo";
    owner.total = big 9007199254740992;
    retained[2] = 22; # The original native array, retained independently of owner.items.
    owner.child.hits = 45;
    port.send(wire_message(v->encode(ref Value.Logical(1))));
    expect(port, "from Limbo,9007199254740992,22,45");
    expect(port, "9007199254740993,9007199254740993");
    expect(port, "Text,3,relay,(ib)");
    expect(port, "AS updated,-9223372036854775808,99,70");
    if (owner.title != "AS updated" || owner.total != big -9223372036854775808 ||
        retained[2] != 99 || owner.items[2] != 71 || owner.child.hits != 70 || indices != 1) {
        raise "typed references did not update the original locations";
    }

    pick returned := typed_message(port.recv()) {
    Structure =>
        if (len returned.attachments != len bindings) {
            raise "forwarded structure lost exact native leases";
        }
        for (i := 0; i < len returned.attachments; ++i) {
            pick slot := returned.attachments[i] {
            Modref =>
                case slot.keys[0].name {
                "title" =>
                    if (slot.reference.readstring() != owner.title) {
                        raise "forwarded string reference";
                    }
                    slot.reference.writestring("forwarded");
                "total" =>
                    if (slot.reference.readbig() != owner.total) {
                        raise "forwarded big reference";
                    }
                    slot.reference.writebig(big -8);
                }
                slot.reference.close();
            * =>
                raise "module reference changed kind";
            }
        }
    * =>
        raise "expected structured reply";
    }
    if (owner.title != "forwarded" || owner.total != big -8) {
        raise "forwarded leases stopped writing through";
    }
    title.close();
    total.close();
    child.close();
    item.close();
    retired(Title);
    retired(Total);
    retired(Child);
    retired(Item);
}


# EN: Verify mixed own slots, graph aliases, and a single-revision Array edit.
# RU: Проверить смешанные слоты, общие узлы и редактирование Array по ревизии.
nestedandarray(port: ref RecordPort)
{
    DataGraph, Node: import v;
    Attachment, Cell, Table: import named;
    pick message := typed_message(port.recv()) {
    Structure =>
        if (len message.attachments != 1) {
            raise "nested AS message must contain one live slot";
        }
        pick slot := message.attachments[0] {
        Shared =>
            slot.cell.setval(ref Value.Numeric(real 47));
            port.send(ref RecordMessage.Typed(message)); # Reconstruct the same alias and self cycle in AS.
            slot.cell.close();
        * =>
            raise "expected a shared slot";
        }
    * =>
        raise "expected structure from ActionScript";
    }
    expect(port, "47,47,cycle,1,shared");

    arraynode := ref Node(Styxvalue->Arraykind, big 3, nil, array[] of {
        Styxvalue->Slot(big 0, ref Value.Numeric(real 3)),
        Styxvalue->Slot(big 1, ref Value.Numeric(real 1)),
        Styxvalue->Slot(big 2, ref Value.Numeric(real 2))
    }, nil);
    graph := v->build(ref DataGraph(ref Value.Link(0), array[] of {arraynode}));
    live := named->shareval(graph);
    port.send(ref RecordMessage.Typed(ref Message.Shared(live)));
    expect(port, "1,2,3|4|7|2,3|2|1,8");
    view := live.view();
    expect(port, "true,false,2,undefined:8");
    pick hole := view.selectindex(0).val() {
    Undefinedval =>
        break;
    * =>
        raise "delete did not leave an empty array slot";
    }
    if (int view[1] != 8) {
        raise "shared Array methods did not update the owner's cell";
    }
    view.close();
    live.close();
}
