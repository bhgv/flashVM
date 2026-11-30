# Copyright (c) 2026 bhgv
# EN: Enforce and preserve hybrid Table access metadata across the paired codecs.
# RU: Проверять и сохранять метаданные доступа гибридного Table между кодеками пары.
implement Test;
include "sys.m";
include "styxnamed.m";

Test: module { init: fn(); };
sys: Sys; # Uploads the SWF and reports failures.
named: Styxnamed; # Rendezvous and local graph operations.
Message, RecordPort, Cell, Table, RecordMessage: import named;

include "named_record_checks.b";
include "named_movie_upload.b";


# EN: A protected key declines deletion and rejects an ordinary assignment.
# RU: Защищённый ключ отклоняет удаление и обычное присваивание.
refuses(slot: ref Table): int
{
    if (slot.delete()) {
        return 0;
    }
    {
        slot.putstring("wrong");
    } exception {
    "Styxnamed Table slot is read-only" =>
        return 1;
    }
    return 0;
}


# EN: Round-trip a FlashVM Table through a mutable cell and build a fixed Limbo Table.
# RU: Пропустить Table FlashVM через изменяемую ячейку и собрать фиксированный Table Limbo.
init()
{
    sys = load Sys Sys->PATH;
    named = load Styxnamed Styxnamed->PATH;
    named->init();
    port := named->open("/table-access-rpc");
    start("table-access.swf");
    pick request := typed_message(port.recv()) {
    Data =>
        cell := named->shareval(request.val);
        view := cell.view();
        if (string view.proof != "false,false,true,false,undefined" ||
            !refuses(view.alias["2"]) || !refuses(view.draft[3]) ||
            !refuses(view.sealed.item) || !refuses(view.sealed.extra)) {
            raise "Table access policy was lost in Limbo";
        }
        view.alias[2] = 12;
        view.sealed.child[0] = 23;
        port.send(ref RecordMessage.Typed(ref Message.Data(view.val())));
        view.close();
        cell.close();
    * =>
        raise "expected a copied Table";
    }

    v := load Styxvalue Styxvalue->PATH;
    v->init();
    native := named->newtable();
    native.label = "limbo";
    native.label.lock();
    native.temp = 1;
    if (!native.temp.delete() || native.label.delete()) {
        raise "local Table deletion ignored the slot policy";
    }
    Value, DataGraph, Node, Slot: import v;
    child := v->build(ref DataGraph(ref Value.Link(0), array[] of {
        ref Node(Styxvalue->Arraykind, big 1, nil, array[] of {Slot(big 0, ref Value.Numeric(29.0))}, nil)
    }));
    native.child.putval(child);
    native.seal();
    if (!refuses(native.extra)) {
        raise "local Table shape remained writable";
    }
    port.send(ref RecordMessage.Typed(ref Message.Data(native.val())));
    native.close();
    proof := wire_body(port.recv(Styxnamed->RawRecords));
    if (len proof < 2 || proof[0] != byte Styxnamed->Text ||
        string proof[1:] != "null,12,5,edit,kept,23,false,limbo,undefined,false,31") {
        raise sys->sprint("FlashVM Table access proof: %s", string proof[1:]);
    }
    port.close();
    sys->print("PASS native table-access RPC paired VMs\n");
}
