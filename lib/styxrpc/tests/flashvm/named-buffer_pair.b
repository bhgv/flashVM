# Copyright (c) 2026 bhgv
# EN: Exercise named FIFO transfers in both directions with live cell and graph messages.
# RU: Проверка FIFO в обе стороны с живыми ячейками и сообщениями-графами.
implement Client;
include "sys.m";
include "styxnamed.m";

Client: module { init: fn(); };
sys: Sys; # VM filesystem used by the SWF launcher.
named: Styxnamed; # Shared named registry binding.
v: Styxvalue; # Portable value codec for the FIFO contents.
Port, Cell, Message, Table: import named;
Value: import v;

include "named_movie_upload.b";


# EN: Check one queued scalar ref, then edit a structured graph through its alias.
# The ActionScript producer has already closed its participant when this starts.
# RU: Проверить скалярную ссылку и изменить граф через алиас. Отправитель
# ActionScript к этому моменту уже закрыл свой порт.
accept_incoming(reader: ref Port): ref Table
{
    pick message := reader.recvval() {
    Shared =>
        pick value := message.cell.getval() {
        Numeric =>
            if (value.value != real 2) {
                raise "buffered scalar ref changed";
            }
        * =>
            raise "buffered scalar ref type changed";
        }
        message.cell.close();
    * =>
        raise "first buffered message lost the reference";
    }
    table := named->project(reader.recvval());
    if (table == nil) {
        raise "second buffered message lost its structured graph";
    }
    return table;
}


# EN: Show that raw and typed port methods exchange the same text bytes.
# RU: Проверить один текстовый формат у байтовых и типизированных методов.
check_wire()
{
    port := named->openbuffered("/fifo-frame", 1);
    port.sendval(ref Message.Data(v->text("OK")));
    wire := port.recv();
    if (len wire != 3 || wire[0] != byte Styxnamed->Text || string wire[1:] != "OK") {
        raise "named string frame differs";
    }
    port.send(wire);
    decoded := port.recvval();
    pick data := decoded {
    Data =>
        if (string named->pack(data)[1:] != "OK") {
            raise "typed reply differs from its raw frame";
        }
    * =>
        raise "named string frame decoded as another message kind";
    }
    port.close();
}


# EN: Send an independently leased cell before AS reads, close it at the source,
# and verify the mutation of a received structured ref after both data ports close.
# RU: Отправить ячейку до чтения AS, закрыть исходную аренду и проверить
# изменение принятой ссылки после закрытия обоих портов данных.
init()
{
    sys = load Sys Sys->PATH;
    v = load Styxvalue Styxvalue->PATH;
    v->init();
    named = load Styxnamed Styxnamed->PATH;
    named->init();
    check_wire();
    reader := named->openbuffered("/fifo-to-dis", 2);
    writer := named->openbuffered("/fifo-to-as", 2);
    sync := named->open("/fifo-sync");
    start("named-buffer.swf");
    entered := sync.recv();
    if (len entered != 7 || string entered[1:] != "queued") {
        raise "AS did not finish enqueueing";
    }
    outgoing := named->shareval(v->text("retained"));
    writer.sendval(ref Message.Shared(outgoing));
    outgoing.close();
    writer.sendval(ref Message.Data(v->text("next")));
    writer.close();
    sync.sendval(ref Message.Data(v->text("queued by Dis")));
    graph := accept_incoming(reader);
    reader.close();
    alias := graph.selectname("alias").selectindex(0);
    alias.putstring("changed in Dis");
    if (graph.selectname("items").selectindex(0).asstring() != "changed in Dis") {
        raise "buffered nested ref missed its original slot";
    }
    sync.sendval(ref Message.Data(v->text("written")));
    proof := sync.recv();
    if (!len proof || string proof[1:] != "retained|next|changed in Dis") {
        raise "AS buffered result or live writeback differed";
    }
    graph.close();
    sync.close();
    sys->print("PASS native named-buffer RPC paired VMs\n");
}
