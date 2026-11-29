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
Port, Cell, Field, Message, Table, RecordPort, RecordMessage, SRecord, SRecordData: import named;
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


# EN: Inspect a Flash vector and a graph, then resolve the latter through the typed recv.
# RU: Просмотреть вектор и граф Flash, затем разрешить граф через типизированный recv.
check_containers(reader, writer: ref RecordPort)
{
    pick vector := reader.recv() {
    Framed =>
        fields := vector.record.nested();
        if (vector.record.tagId != big Styxnamed->RecordVector || len fields != 2 ||
            string (hd fields).data().bytes() != "from Flash" ||
            (hd tl fields).tagId != big Styxnamed->Cellref) {
            raise "vector fields did not get individual S-records";
        }
    * =>
        raise "vector S-record missing";
    }
    pick structure := reader.recv() {
    Framed =>
        records := structure.record.nested();
        if (structure.record.tagId != big Styxnamed->RecordStructure || len records < 3 ||
            (hd records).tagId != big Styxnamed->Snapshot ||
            (hd tl records).tagId != big Styxnamed->RecordPath ||
            (hd tl tl records).tagId != big Styxnamed->Cellref) {
            raise "structure children did not get individual S-records";
        }
        decoder := named->openrecordnested("/nested-typed-loopback", 1, Styxnamed->MixedRecords);
        decoder.send(structure);
        pick decoded := decoder.recv() {
        Typed =>
            graph := named->project(decoded.message);
            graph.selectname("alias").selectindex(0).putstring("updated through nested wire");
            if (graph.selectname("items").selectindex(0).asstring() != "updated through nested wire") {
                raise "nested structure lost alias or live path";
            }
            graph.close();
        * =>
            raise "typed recv did not decode nested structure";
        }
        decoder.close();
        cell := named->shareval(v->text("cell from Limbo"));
        fields := array[] of {ref Field.Data(v->text("vector from Limbo")), ref Field.Shared(cell)};
        writer.send(ref RecordMessage.Typed(ref Message.Mixed(fields)));
        cell.close();
        writer.send(structure);
    * =>
        raise "structure S-record missing";
    }
}


# EN: Inspect all received wire forms and echo the exact nested record back.
# RU: Проверить все входные формы и вернуть вложенную запись байт в байт.
check_records(reader, writer: ref RecordPort, sync: ref Port)
{
    pick text := reader.recv() {
    Framed =>
        if (text.record.tagId != big Styxnamed->Text || string text.record.data().bytes() != "OK") {
            raise "S-record typed body differs";
        }
    * =>
        raise "typed value was not framed";
    }
    pick body := reader.recv() {
    Framed =>
        if (body.record.tagId != big Styxnamed->ByteData ||
            body.record.data().length() != 2 || body.record.data().at(1) != 255) {
            raise "S-record byte body differs";
        }
    * =>
        raise "byte body was not framed";
    }
    writer.send(ref RecordMessage.Typed(ref Message.Data(v->text("Limbo"))));
    writer.send(ref RecordMessage.Bytes(named->recorddata(array[] of {byte 255, byte 0})));
    expected: string;
    pick sequence := reader.recv() {
    Framed =>
        children := sequence.record.nested();
        if (len children != 2 || (hd children).data().at(1) != 255 ||
            string (hd tl children).data().bytes() != "OK") {
            raise "S-record sequence differs";
        }
        record := sequence.record;
        expected = sys->sprint("Limbo|SRecordData|255|1|2|%d|%d|%bd|%bd|%d|2|12|255|String|79",
            record.at(0), record.at(0), record.crc, record.crc, record.length());
        writer.send(sequence);
    * =>
        raise "nested record was wrapped again";
    }
    pick extracted := reader.recv() {
    Framed =>
        if (extracted.record.tagId != big Styxnamed->Text || string extracted.record.data().bytes() != "OK") {
            raise "reframed body lost its schema";
        }
    * =>
        raise "reframed body missing";
    }
    check_containers(reader, writer);
    proof := sync.recv();
    expected += "|vector from Limbo|cell from Limbo|updated through nested wire|updated through nested wire|updated through nested wire";
    if (string proof[1:] != expected) {
        raise "AS S-record fields differ: " + string proof[1:];
    }
    reader.close();
    writer.close();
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
    recordreader := named->openrecordnested("/srecord-to-dis", 6, Styxnamed->RawRecords);
    recordwriter := named->openrecordnested("/srecord-to-as", 5, Styxnamed->MixedRecords);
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
    check_records(recordreader, recordwriter, sync);
    sync.close();
    sys->print("PASS native named-buffer RPC paired VMs\n");
}
