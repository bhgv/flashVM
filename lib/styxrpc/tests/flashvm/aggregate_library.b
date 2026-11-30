# Copyright (c) 2026 bhgv
# EN: Process a mixed message in a real typed RPC and project a cyclic native pick.
# RU: Обработать смешанное сообщение в типизированном RPC и спроецировать циклический pick.
implement Relay;
include "sys.m";
include "styxnamed.m";
include "unibus.m";

Relay: module
{
    turn: fn(input: chan of array of byte): chan of array of byte; # Echo refs and return a native graph.
    transform: fn(input: array of byte): array of byte; # One by-value typed RPC, with no channel operand.
    relay: fn(input: chan of array of byte): chan of array of byte; # Move an unclaimed wire element.
};

Branch: adt
{
    next: ref Branch; # Native recursive reference.
    pick {
    Title =>
        label: string; # Payload of the text branch.
    Count =>
        count: int; # Payload of the numeric branch.
    }
};


# EN: Write the selected native pick case to the corresponding Table.
# RU: Записать выбранную нативную ветвь pick в соответствующий Table.
putbranch(named: Styxnamed, branch: ref Branch, table: ref Styxnamed->Table)
{
    Table: import named;
    view: ref Table = table;
    pick selected := branch {
    Title =>
        view.tag = "Title";
        view.label = selected.label;
    Count =>
        view.tag = "Count";
        view.count = selected.count;
    }
}


# EN: Encode a two-node native cycle using ordinary Table members and one back edge.
# RU: Закодировать нативный цикл из двух узлов через обычные поля Table и обратную ссылку.
cycletable(named: Styxnamed, root: ref Branch): ref Styxnamed->Table
{
    Table: import named;
    first := named->newtable();
    putbranch(named, root, first);
    child := named->newtable();
    putbranch(named, root.next, child);
    first.next = child;
    child.close(); # first now owns a local copy of the child.
    first.next.next = first; # Within one graph this is an identity edge.
    return first;
}


# EN: Transform native pick data through a copied Table graph on one typed export.
# RU: Преобразовать нативный pick через граф Table по значению в одном типизированном экспорте.
transform(input: array of byte): array of byte
{
    named := load Styxnamed Styxnamed->PATH;
    Table, Message, RecordMessage, SRecord: import named;
    named->init();
    pick decoded := named->unpack(input) {
    Typed =>
        return transform_value(named, decoded.message);
    }
    raise "typed graph has no portable value";
}


# EN: Transform the decoded copied graph and return its complete bytes to RPC.
# RU: Преобразовать распакованный граф-копию и вернуть его полные байты через RPC.
transform_value(named: Styxnamed, message: ref Styxnamed->Message): array of byte
{
    Table, Message, RecordMessage, SRecord: import named;
    view := named->project(message);
    tag := string view.tag;
    nexttag := string view.next.tag;
    title := string view.label;
    if (tag != "Title" || nexttag != "Count" || title != string view.next.next.label) {
        raise "invalid typed Table pick cycle";
    }
    count := int view.next.count;
    numeric := int view[2];
    name := string view["2"];
    view.close();
    first := ref Branch.Title(nil, title);
    second := ref Branch.Count(first, count+1);
    first.next = second;
    table := cycletable(named, first);
    table[2] = numeric;
    table["2"] = name;
    packed := named->pack(ref Message.Data(table.val()), Styxnamed->RawRecords);
    table.close();
    pick full := packed {
    Framed =>
        return full.record.bytes();
    }
    raise "pack did not return a complete S-record";
}


# EN: Close an individually adopted named lease after the next packet owns it.
# RU: Закрыть индивидуальную аренду после передачи удержания следующему пакету.
close_named(named: Styxnamed, value: ref Styxnamed->Cell)
{
    Cell: import named;
    cell: ref Cell = value;
    cell.close();
}


# EN: Pack a sole live cell as a root or sequence child and retire its original lease.
# RU: Упаковать единственную живую ячейку как корень или дочернюю запись и снять исходную аренду.
closed_carrier(named: Styxnamed, values: Styxvalue, text: string, mode, sequence: int): ref Styxnamed->RecordMessage
{
    Cell, Message, RecordMessage: import named;
    fresh := named->shareval(values->text(text));
    message := ref Message.Shared(fresh);
    packed: ref RecordMessage;
    if (sequence) {
        codec := load Unibus Unibus->PATH;
        descriptor := fresh.payload();
        child := codec->srecordpack(big Styxnamed->Cellref, descriptor[1:]);
        frame := named->srecord(codec->srecordpack(big 13, child));
        packed = named->pack(frame, mode);
    } else {
        packed = named->pack(message, mode);
    }
    close_named(named, fresh);
    return packed;
}


# EN: Forward one wire element without taking its reference ticket.
# RU: Переслать сетевой элемент без погашения его жетона ссылки.
relay(input: chan of array of byte): chan of array of byte
{
    output := chan[1] of array of byte;
    output <-= <-input;
    return output;
}


# EN: Update the original exports through their descriptors and return both messages.
# RU: Изменить исходные экспорты через дескрипторы и вернуть оба сообщения.
turn(input: chan of array of byte): chan of array of byte
{
    named := load Styxnamed Styxnamed->PATH;
    refs := load Styxmodref Styxmodref->PATH;
    if (named == nil || refs == nil) {
        raise "missing typed graph codecs";
    }
    values := load Styxvalue Styxvalue->PATH;
    RecordMessage: import named;

    named->init();
    refs->init();
    pick received := input.recv() {
    Typed =>
        return turn_message(named, values, refs, received.message);
    }
    raise "expected a typed carrier message";
}


# EN: Operate on the decoded graph and send the original capabilities back.
# RU: Обработать распакованный граф и вернуть исходные живые ссылки.
turn_message(named: Styxnamed, values: Styxvalue, refs: Styxmodref,
    message: ref Styxnamed->Message): chan of array of byte
{
    Attachment, Message, Table, RecordMessage: import named;
    Cell: import refs;
    output := chan[4] of array of byte;
    pick record := message {
    Structure =>
        if (len record.attachments != 3) {
            raise "mixed typed graph lost its leaves";
        }
        view := named->project(message);
        if (named->typeof(view.data[0]) != "big" || named->typeof(view.data[1]) != "string" ||
            named->typeof(view) != "Table") {
            raise "typeof lost a projected slot type";
        }
        title := string view.loop.title;
        exact: big;
        exact = view.loop.data[0];
        original := string view.data[1];
        if (title != "roundtrip" || exact != big 9007199254740992 || original != "last" ||
            int view.loop[2] != 19 || string view.loop["2"] != "named" ||
            string view.data[2] != "carrier seed") {
            raise "typed projection lost its snapshot or exact leaves";
        }
        rejected := 0;
        {
            view.loop.title = "invalid write";
        } exception {
            "*" =>
                rejected = 1;
        }
        if (!rejected) {
            raise "copied projection member accepted a write";
        }
        view.loop.data[0] = exact+big 1;
        if (big view.data[0] != exact+big 1) {
            raise "two slots lost the same live capability";
        }
        view.loop.data[1] = "native";
        view.loop.data[2] = "native carrier";
        view.close();
        output.send(message);
        for (i := 0; i < len record.attachments; ++i) {
            pick slot := record.attachments[i] {
            Modref =>
                slot.reference.close();
            Shared =>
                close_named(named, slot.cell);
            }
        }
        values->init();
        output.send(closed_carrier(named, values, "closed Limbo issuer", Styxnamed->RawRecords, 0));
        output.send(closed_carrier(named, values, "body view", Styxnamed->ByteRecords, 0));
        output.send(closed_carrier(named, values, "nested view", Styxnamed->RawRecords, 1));
    * =>
        raise "expected a typed structured message";
    }
    return output;
}
