# Copyright (c) 2026 bhgv
# EN: Verify independent C SDK transfers of FIFO cells and live module references.
# RU: Проверка обмена ячейками FIFO и живыми ссылками модулей с самостоятельным SDK C.
implement Client;
include "sys.m";
include "styxnamed.m";
include "styxnodes.m";

Client: module { init: fn(); };
named: Styxnamed; # Registry binding.
refs: Styxmodref; # Exact module reference adapter.
nodes: Styxnodes; # Owner's positioned callback files.
sys: Sys; # Runtime filesystem and clocks.
Cell, Message, RecordPort, RecordMessage, SRecord, SRecordData, Table: import named;
Node: import nodes;
Slots: con 2; # Number of frames in each test FIFO.
Export: con "/mounted/fifo-dis.dis/.var/value"; # Reused after retiring the original identity.
SdkLabel: con "mounted/fifo-sdk.dis/.var/label"; # Counted string owned by the independent SDK.
TextHeader: con 3; # Wire tag and UInt16BE length before the UTF-8 bytes.


# EN: Wait for an acknowledgement from the independent SDK.
# RU: Дождаться подтверждения от самостоятельного SDK.
check_ready(port: ref RecordPort)
{
    pick packet := port.recv() {
    Boolval =>
        if (packet.value == 1) {
            return;
        }
    }
    raise "C SDK did not confirm the lease transfer";
}


# EN: Replay a received body after both original ports close, then attach its cell.
# RU: Переслать полученное тело после закрытия исходных портов и присоединить ячейку.
check(reader: ref RecordPort)
{
    pick packet := reader.recv(Styxnamed->RawRecords) {
    Framed =>
        body := packet.record.data();
        reader.close();
        writer := named->openrecord("/sdk-fifo-replay", 1, Styxnamed->MixedRecords);
        returned := named->openrecord("/sdk-fifo-replay", 1, Styxnamed->MixedRecords);
        writer.send(ref RecordMessage.Bytes(body));
        writer.close();
        checkcell(returned);
    * =>
        raise "C FIFO did not return the complete record";
    }
}


# EN: Confirm the re-enqueued cell matches the C producer's initial value.
# RU: Проверить исходное значение ячейки C после повторной постановки в очередь.
checkcell(port: ref RecordPort)
{
    pick incoming := port.recv() {
    Reference =>
        lease := incoming.target.capture();
        raw := lease.get();
        if (len raw != 2 || raw[0] != byte Styxnamed->Boolean || raw[1] != byte 1) {
            raise "C FIFO cell value changed";
        }
        port.close();
        lease.close();
        incoming.target.close();
    * =>
        raise "C FIFO frame lost its cell";
    }
}


# EN: Read a standard reference variant as a live view with the reported native kind.
# RU: Прочитать стандартную ссылку как живое представление указанного нативного типа.
recvref(reader: ref RecordPort, kind: string): ref Table
{
    pick incoming := reader.recv() {
    Reference =>
        if (named->typeof(incoming.target) == kind) {
            return incoming.target;
        }
    }
    raise "incorrect kind in SDK module reference";
}


# EN: Complete the exact positioned Int32 transfers and report the variable's final value.
# RU: Закончить точные позиционные передачи Int32 и вернуть итоговое значение переменной.
serve(node: ref Node, value, count: int, done: chan of int)
{
    for (i := 0; i < count; ++i) {
        (request, at) := nodes->recvat(node);
        if (at != big 0 || len request.buffer != 4) {
            node.refuse(request);
            raise "wrong positioned Int32 reference transfer";
        }
        case request.operation {
        "r" =>
            for (j := 0; j < 4; ++j) {
                request.buffer[j] = byte (value >> ((3-j)*8));
            }
        "w" =>
            value = int request.buffer[0];
            if (value >= 128) {
                value -= 256;
            }
            for (j := 1; j < 4; ++j) {
                value = (value << 8) | int request.buffer[j];
            }
        * =>
            node.refuse(request);
            raise "unexpected Int32 reference operation";
        }
        if (!node.reply(request, 4)) {
            raise "Int32 reference response was not accepted";
        }
    }
    done <-= value;
}


# EN: Return only when the exact retired path is absent; bound async fid retirement.
# RU: Вернуться после снятия точного пути, ограничив ожидание отложенного закрытия fid.
wait_retired()
{
    for (i := 0; i < 200; ++i) {
        (status, nil) := sys->stat(Export);
        if (status < 0) {
            return;
        }
        sys->sleep(10);
    }
    raise "DisVM publication still visible after retirement";
}


# EN: Retry a confirmed short-count refusal with the same open remote fid.
# RU: Повторить чтение после подтверждённого отказа на том же открытом fid.
check_short_string()
{
    fid := sys->open("/peer/" + SdkLabel, Sys->OREAD);
    text := array of byte "é";
    frame := array[TextHeader + len text] of byte;
    if (fid == nil || sys->read(fid, frame, len frame - 1) >= 0) {
        raise "SDK accepted a read that cannot hold the whole string";
    }
    if (sys->read(fid, frame, len frame) != len frame || frame[0] != byte Styxnamed->Text ||
        frame[1] != byte 0 || int frame[2] != len text || string frame[TextHeader:] != "é") {
        raise "SDK refused the complete string on the same fid";
    }
}


# EN: Mutate C-owned signed big and nullable text through forwarded standard references.
# RU: Изменить знаковый big и допускающую nil строку владельца C через пересланные ссылки.
check_sdk_exports(reader, writer: ref RecordPort)
{
    check_short_string();
    wide := named->project(ref Message.Modref(
        refs->capturetyped("mounted/fifo-sdk.dis/.var/wide", 1, Styxmodref->Big)));
    label := named->project(ref Message.Modref(
        refs->capturetyped(SdkLabel, 1, Styxmodref->String)));
    writer.send(ref RecordMessage.Reference(wide));
    writer.send(ref RecordMessage.Reference(label));
    wide.close();
    label.close();
    wide = recvref(reader, "big");
    label = recvref(reader, "string");
    if (wide.asbig() != big 9223372036854775807 || label.asstring() != "é") {
        raise "C-owned module references lost their original values";
    }
    wide.putbig(big -9223372036854775808);
    label.putstring(nil);
    wide.close();
    label.close();
}


# EN: Publish DisVM aliases in both modes, then replace their exact native file.
# RU: Опубликовать ссылки DisVM в двух режимах и затем заменить их нативный файл.
check_dis_exports(reader, writer: ref RecordPort)
{
    node := nodes->publishat(Export, "rw", big 4);
    done := chan of int;
    spawn serve(node, 41, 5, done);
    owned := named->project(ref Message.Modref(refs->capturelocal(Export[1:], 1)));
    readonly := named->project(ref Message.Modref(refs->capturelocal(Export[1:], 0)));
    writer.send(ref RecordMessage.Reference(owned));
    writer.send(ref RecordMessage.Reference(readonly));
    owned.close();
    readonly.close();
    owned = recvref(reader, "int");
    readonly = recvref(reader, "int");
    minimum := -2147483647-1;
    changed := owned.asint();
    observed := readonly.asint();
    final := <-done;
    if (changed != minimum || observed != minimum || final != minimum) {
        raise sys->sprint("SDK write did not update DisVM export: %d %d %d; want %d", changed, observed, final, minimum);
    }
    owned.close();
    readonly.close();
    node.close();
    wait_retired();
    node = nodes->publishat(Export, "rw", big 4);
    spawn serve(node, 99, 2, done);
    fresh := named->project(ref Message.Modref(refs->capturelocal(Export[1:], 1)));
    writer.send(ref RecordMessage.Reference(fresh));
    returned := recvref(reader, "int");
    observed = returned.asint();
    final = <-done;
    if (observed != 99 || final != 99) {
        raise "SDK replacement reference changed the new DisVM export";
    }
    returned.close();
    fresh.close();
    node.close();
}


# EN: Publish readiness after enrolling both queues, then run both lease transfers.
# RU: Объявить готовность после открытия обеих очередей, затем передать обе аренды.
init()
{
    sys = load Sys Sys->PATH;
    values := load Styxvalue Styxvalue->PATH;
    values->init();
    named = load Styxnamed Styxnamed->PATH;
    named->init();
    refs = load Styxmodref Styxmodref->PATH;
    refs->init();
    nodes = load Styxnodes Styxnodes->PATH;
    nodes->init();
    reader := named->openrecord("/sdk-fifo-to-dis", Slots, Styxnamed->MixedRecords);
    writer := named->openrecord("/sdk-fifo-to-c", Slots, Styxnamed->MixedRecords);
    sync := named->open("/sdk-fifo-sync");
    recordsin := named->openrecord("/sdk-srecord-in", Slots, Styxnamed->RawRecords);
    recordsout := named->openrecord("/sdk-srecord-out", Slots, Styxnamed->MixedRecords);
    modulein := named->openrecord("/sdk-module-to-dis", Slots, Styxnamed->MixedRecords);
    moduleout := named->openrecord("/sdk-module-from-dis", Slots, Styxnamed->MixedRecords);
    marker := sys->open("/sdk-ready", Sys->OWRITE);
    ready := array[] of {byte '1'};
    if (marker == nil || sys->write(marker, ready, len ready) != len ready) {
        raise "failed to signal FIFO readiness";
    }
    check_ready(sync);
    check(reader);
    cell := named->shareval(values->text("Dis"));
    writer.send(ref RecordMessage.Typed(ref Message.Shared(cell)));
    writer.close();
    cell.close();
    sync.send(ref RecordMessage.Boolval(1)); # The source and producer have closed.
    check_ready(sync);
    pick packet := recordsin.recv() {
    Framed =>
        if (packet.record.tagId != big Styxnamed->ByteData || packet.record.data().at(1) != 255) {
            raise "C S-record body differs";
        }
        recordsout.send(packet);
    * =>
        raise "C S-record missing";
    }
    recordsout.send(ref RecordMessage.Typed(ref Message.Data(values->text("Dis"))));
    recordsin.close();
    recordsout.close();
    sync.close();
    check_sdk_exports(modulein, moduleout);
    check_dis_exports(modulein, moduleout);
    moduleout.send(ref RecordMessage.Boolval(1));
    modulein.close();
    moduleout.close();
    # The SDK retires its connection only after reading the last buffered reply.
    # SDK закрывает соединение только после чтения последнего ответа.
    for (i := 0; i < 300; ++i) {
        (status, nil) := sys->stat("/peer/mounted/fifo-sdk.dis/.var/wide");
        if (status < 0) {
            sys->print("PASS DisVM named FIFO lease transfer\n");
            return;
        }
        sys->sleep(10);
    }
    raise "C SDK did not retire the completed session";
}
