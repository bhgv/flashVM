# Copyright (c) 2026 bhgv
# EN: Exercise named FIFO transfers in both directions with live cell and graph messages.
# RU: Проверка FIFO в обе стороны с живыми ячейками и сообщениями-графами.
implement Client;
include "sys.m";
include "styxnamed.m";
include "unibus.m";

Client: module { init: fn(); };
sys: Sys; # VM filesystem used by the SWF launcher.
named: Styxnamed; # Shared named registry binding.
v: Styxvalue; # Portable value codec for the FIFO contents.
Port, Cell, Field, Message, Table, RecordPort, RecordMessage, SRecord, SRecordData: import named;
typeof: import named;
Value: import v;

include "named_movie_upload.b";


# EN: Check one queued scalar ref, then edit a structured graph through its alias.
# The ActionScript producer has already closed its participant when this starts.
# RU: Проверить скалярную ссылку и изменить граф через алиас. Отправитель
# ActionScript к этому моменту уже закрыл свой порт.
accept_incoming(reader: ref Port): ref Table
{
    pick message := named->unpacklegacy(reader.recv()) {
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
    table := named->project(named->unpacklegacy(reader.recv()));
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
    port.send(named->packlegacy(ref Message.Data(v->text("OK"))));
    wire := port.recv();
    if (len wire != 3 || wire[0] != byte Styxnamed->Text || string wire[1:] != "OK") {
        raise "named string frame differs";
    }
    port.send(wire);
    decoded := named->unpacklegacy(port.recv());
    pick data := decoded {
    Data =>
        if (string named->packlegacy(data)[1:] != "OK") {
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
        decoder := named->openrecord("/nested-typed-loopback", 1, Styxnamed->MixedRecords);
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
            body.record.data().length() != 2 || body.record.data()[1] != 255) {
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
        if (len children != 2 || (hd children).data()[1] != 255 ||
            string (hd tl children).data().bytes() != "OK") {
            raise "S-record sequence differs";
        }
        record := sequence.record;
        expected = sys->sprint("Limbo|SRecordData|255|1|2|%d|%d|%bd|%bd|%d|2|12|255|String|79",
            record[0], record[0], record.crc, record.crc, record.length());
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
    writer.send(ref RecordMessage.Byteval(byte 255));
    writer.send(ref RecordMessage.Intval(-2147483647-1));
    writer.send(ref RecordMessage.Bigval(big -9223372036854775808));
    proof := sync.recv();
    expected += "|vector from Limbo|cell from Limbo|updated through nested wire|updated through nested wire|updated through nested wire" +
        "|255|-2147483648|-9223372036854775808";
    if (string proof[1:] != expected) {
        raise "AS S-record fields differ: " + string proof[1:];
    }
    reader.close();
    writer.close();
}


# EN: Exercise default scalar picks and receive a live Table after its sender closes.
# RU: Проверить стандартные скалярные варианты и получить живой Table после закрытия отправителя.
check_standard()
{
    port := named->openrecord("/standard-values", 8, Styxnamed->MixedRecords);
    port.send(ref RecordMessage.Textval("payload"));
    port.send(ref RecordMessage.Realval(12.5));
    port.send(ref RecordMessage.Boolval(1));
    port.send(ref RecordMessage.Nullval(0));
    port.send(ref RecordMessage.Undefinedval(0));
    port.send(ref RecordMessage.Bigval(big 9223372036854775807));
    cell := named->shareval(v->text("retained standard reference"));
    source := cell.view();
    port.send(ref RecordMessage.Reference(source));
    source.close();
    cell.close();
    count := 0;
    for (i := 0; i < 7; ++i) {
        pick message := port.recv() {
        Textval =>
            count += int (i == 0 && message.value == "payload");
        Realval =>
            count += int (i == 1 && message.value == 12.5);
        Boolval =>
            count += int (i == 2 && message.value == 1);
        Nullval =>
            count += int (i == 3);
        Undefinedval =>
            count += int (i == 4);
        Bigval =>
            count += int (i == 5 && message.value == big 9223372036854775807);
        Reference =>
            view: ref Table = message.target;
            count += int (i == 6 && typeof(view) == "string" &&
                view.asstring() == "retained standard reference");
            view.putreal(7.5);
            if (typeof(view) != "real") {
                raise "typeof did not follow the live value type";
            }
            view.close();
        }
    }
    if (count != 7) {
        raise "standard S-record values differ";
    }
    port.close();
}


# EN: Forward the body and frame of a text value, then receive its typed form on the same port.
# RU: Переслать тело и кадр строки, затем получить её типизированное значение на том же порту.
check_receive_views()
{
    port := named->openrecord("/record-views", 1, Styxnamed->MixedRecords);
    port.send(ref RecordMessage.Textval("same value"));
    rejected := 0;
    {
        invalid := port.recv(3);
    } exception {
        "invalid S-record receive mode" =>
            rejected = 1;
    }
    if (!rejected) {
        raise "invalid receive mode was accepted";
    }
    pick body := port.recv(Styxnamed->ByteRecords) {
    Bytes =>
        if (body.data.origin.tagId != big Styxnamed->Text || string body.data.bytes() != "same value") {
            raise "explicit body receive lost its original schema";
        }
        port.send(body);
    * =>
        raise "explicit body receive returned another view";
    }
    pick raw := port.recv(Styxnamed->RawRecords) {
    Framed =>
        if (raw.record.tagId != big Styxnamed->Text || string raw.record.data().bytes() != "same value") {
            raise "explicit frame receive lost its original payload";
        }
        port.send(raw);
    * =>
        raise "explicit frame receive returned another view";
    }
    pick value := port.recv() {
    Textval =>
        if (value.value != "same value") {
            raise "typed receive lost its original text";
        }
    * =>
        raise "receive override changed the port default";
    }
    port.close();
}


# EN: Exchange typed values through the no-profile rendezvous on both VMs.
# RU: Обменяться типизированными значениями через встречу без параметра профиля.
check_default(port: ref RecordPort)
{
    port.send(ref RecordMessage.Textval("default-dis"));
    pick reply := port.recv() {
    Textval =>
        if (reply.value != "default-dis-as") {
            raise "default FlashVM port did not receive the Limbo value";
        }
    * =>
        raise "default Limbo port did not receive a typed value";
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
    check_receive_views();
    check_standard();
    check_wire();
    reader := named->openbuffered("/fifo-to-dis", 2);
    writer := named->openrecord("/fifo-to-as", 2, Styxnamed->MixedRecords);
    sync := named->openbuffered("/fifo-sync", 0);
    recordreader := named->openrecord("/srecord-to-dis", 6, Styxnamed->RawRecords);
    recordwriter := named->openrecord("/srecord-to-as", 5, Styxnamed->MixedRecords);
    defaultport := named->open("/record-default");
    start("named-buffer.swf");
    check_default(defaultport);
    entered := sync.recv();
    if (len entered != 7 || string entered[1:] != "queued") {
        raise "AS did not finish enqueueing";
    }
    outgoing := named->shareval(v->text("retained"));
    frame := named->packlegacy(ref Message.Shared(outgoing));
    codec := load Unibus Unibus->PATH;
    child := codec->srecordpack(big int frame[0], frame[1:]);
    sequence := named->srecord(codec->srecordpack(big Styxnamed->RecordSequence, child));
    writer.send(ref RecordMessage.Framed(sequence));
    outgoing.close();
    writer.send(ref RecordMessage.Textval("next"));
    writer.close();
    sync.send(named->packlegacy(ref Message.Data(v->text("queued by Dis"))));
    graph := accept_incoming(reader);
    reader.close();
    alias := graph.selectname("alias").selectindex(0);
    alias.putstring("changed in Dis");
    if (graph.selectname("items").selectindex(0).asstring() != "changed in Dis") {
        raise "buffered nested ref missed its original slot";
    }
    sync.send(named->packlegacy(ref Message.Data(v->text("written"))));
    proof := sync.recv();
    if (!len proof || string proof[1:] != "retained|next|changed in Dis") {
        raise "AS buffered result or live writeback differed";
    }
    graph.close();
    check_records(recordreader, recordwriter, sync);
    sync.close();
    sys->print("PASS native named-buffer RPC paired VMs\n");
}
