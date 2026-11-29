# Copyright (c) 2026 bhgv
# EN: Verify independent C SDK transfers to and from the DisVM named FIFO registry.
# RU: Проверка обмена с самостоятельным SDK C через реестр FIFO DisVM.
implement Client;
include "sys.m";
include "styxnamed.m";

Client: module { init: fn(); };
named: Styxnamed; # Registry binding.
Port, Cell, Message, RecordPort, RecordMessage, SRecord, SRecordData: import named;
Slots: con 2; # Number of frames in each test FIFO.


# EN: Attach a received cell and confirm its value after the producer closes.
# RU: Принять ячейку и проверить значение после закрытия писателя.
check(reader: ref Port)
{
    pick incoming := reader.recvval() {
    Shared =>
        raw := incoming.cell.get();
        if (len raw != 2 || raw[0] != byte Styxnamed->Boolean || raw[1] != byte 1) {
            raise "C FIFO cell value changed";
        }
        reader.close();
        incoming.cell.close();
    * =>
        raise "C FIFO frame lost its cell";
    }
}


# EN: Publish readiness after enrolling both queues, then run both lease transfers.
# RU: Объявить готовность после открытия обеих очередей, затем передать обе аренды.
init()
{
    sys := load Sys Sys->PATH;
    values := load Styxvalue Styxvalue->PATH;
    values->init();
    named = load Styxnamed Styxnamed->PATH;
    named->init();
    reader := named->openbuffered("/sdk-fifo-to-dis", Slots);
    writer := named->openbuffered("/sdk-fifo-to-c", Slots);
    sync := named->open("/sdk-fifo-sync");
    recordsin := named->openrecordnested("/sdk-srecord-in", Slots, Styxnamed->RawRecords);
    recordsout := named->openrecordnested("/sdk-srecord-out", Slots, Styxnamed->MixedRecords);
    marker := sys->open("/sdk-ready", Sys->OWRITE);
    ready := array[] of {byte '1'};
    if (marker == nil || sys->write(marker, ready, len ready) != len ready) {
        raise "failed to signal FIFO readiness";
    }
    queued := sync.recv();
    if (len queued != 2 || queued[0] != byte Styxnamed->Boolean || queued[1] != byte 1) {
        raise "C SDK did not enqueue the first cell";
    }
    check(reader);
    cell := named->shareval(values->text("Dis"));
    writer.sendval(ref Message.Shared(cell));
    writer.close();
    cell.close();
    sync.send(queued); # Tell C that the source and producer have closed.
    observed := sync.recv();
    if (len observed != 2 || observed[0] != byte Styxnamed->Boolean || observed[1] != byte 1) {
        raise "C SDK did not adopt the FIFO cell";
    }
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
    sys->print("PASS DisVM named FIFO lease transfer\n");
}
