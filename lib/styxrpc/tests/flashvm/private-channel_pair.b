# Copyright (c) 2026 bhgv
# EN: Open a FlashVM private token, return a large mixed value, and verify lease retirement.
# RU: Открыть частный жетон FlashVM, вернуть большое смешанное значение и проверить отзыв.
implement Client;
include "sys.m";
include "styxnamed.m";

Client: module { init: fn(); };
sys: Sys; # Mounted system services.
named: Styxnamed; # Portable channel client through ordinary file operations.
RecordMessage, RecordPort, Message, Field, Cell: import named;
values: Styxvalue; # Codec for tagged values inside mixed messages.
Value: import values;

include "named_movie_upload.b";

Textbytes: con 1048576; # Size of the received text field excluding S-record framing.


# EN: Read the next string from an open mixed port or fail the protocol check.
# RU: Прочитать следующую строку из смешанного порта или прервать проверку.
text(port: ref RecordPort): string
{
    pick item := port.recv() {
    Textval =>
        return item.value;
    }
    raise "private channel expected text";
}


# EN: Extract the original lease and validate the large string in one vector.
# RU: Извлечь исходную аренду и проверить большую строку из одного вектора.
checked(message: ref RecordMessage): (ref Cell, array of ref Field)
{
    pick record := message {
    Typed =>
        pick mixed := record.message {
        Mixed =>
            if (len mixed.items == 2) {
                pick field := mixed.items[1] {
                Data =>
                    pick value := field.val {
                    Textual =>
                        if (len value.bytes != Textbytes || string value.bytes[:16] != "0123456789abcdef" ||
                            string value.bytes[Textbytes-16:] != "0123456789abcdef") {
                            raise "private channel changed the large field";
                        }
                        pick live := mixed.items[0] {
                        Shared =>
                            return (live.cell, mixed.items);
                        }
                    }
                }
            }
        }
    }
    raise "private channel expected a reference and text in one record";
}


# EN: Read the leased number through the same shared cell after closing its channel.
# RU: Прочитать число из общей ячейки после закрытия её канала.
number(cell: ref Cell): real
{
    pick current := values->decode(cell.get()) {
    Numeric =>
        return current.value;
    }
    raise "private channel cell is not numeric";
}


# EN: Confirm that a capability cannot join after the last fid retires.
# RU: Проверить, что после закрытия последнего fid подключение по жетону отклоняется.
expired(token: string): int
{
    {
        port := named->open(token);
        port.close();
    } exception {
        "named channel request failed:*" =>
            return 1;
    }
    return 0;
}


# EN: Run the exchange, then disconnect with the peer demonstrably waiting on recv.
# RU: Выполнить обмен и отключиться, когда партнёр уже ожидает в recv.
init()
{
    sys = load Sys Sys->PATH;
    named = load Styxnamed Styxnamed->PATH;
    values = load Styxvalue Styxvalue->PATH;
    if (named == nil || values == nil) {
        raise "cannot load the private channel codecs";
    }
    named->init();
    values->init();

    sync := named->open("/private-sync");
    start("private-channel.swf");
    flashToken := text(sync);
    incoming := named->open(flashToken);
    outgoing := named->openrecord("", 1, named->MixedRecords);
    sync.send(ref RecordMessage.Textval(outgoing.token));

    (cell, items) := checked(incoming.recv());
    cell.set(values->encode(ref Value.Numeric(41.0)));
    outgoing.send(ref RecordMessage.Typed(ref Message.Mixed(items)));
    if (text(sync) != "released") {
        raise "FlashVM did not close its first fid";
    }
    incoming.close();
    if (!expired(flashToken)) {
        raise "private channel token survived its last fid";
    }
    final := number(cell);
    if (final != 81.0) {
        raise sys->sprint("private channel reference ended at %g, expected 81", final);
    }
    if (text(sync) != "waiting") {
        raise "FlashVM did not enter the final recv";
    }
    cell.close();
    outgoing.close();
    sync.close();
    sys->print("PASS native private-channel RPC paired VMs\n");
}
