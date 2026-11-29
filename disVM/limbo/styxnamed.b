# Copyright (c) 2026 bhgv
# EN: Access the paired named channel service with independent file descriptors.
# RU: Доступ к именованным каналам пары через независимые дескрипторы.
implement Styxnamed;
include "sys.m";
include "styxnamed.m";

sys: Sys; # Owned module initialized before use.
values: Styxvalue; # Typed codec, optional for callers of the raw interface.
Value, DataGraph, Node, Slot, Tableaccess: import values;
Open, Read, Write, Newcell, Attachcell, Getcell, Setcell, Samplecell, Commitcell: con iota+1; # Request opcodes.
Header: con 5; # Request header, bytes.
Reply: con 4; # Reply length prefix, bytes.
Maxframe: con 65536; # Maximum payload in one request.
Idlems: con 10; # Sleep between empty polls.
Token: con 24; # Cell capability byte count.
Vectorhead: con 2; # Tag and field count.
Vectorlength: con 4; # Big-endian field extent.
Intrefbytes: con 8; # Legacy Int32 descriptor byte count.


# EN/RU: See styxnamed.m. / См. styxnamed.m.
init()
{
    sys = load Sys Sys->PATH;
    values = load Styxvalue Styxvalue->PATH;
    if (values != nil) {
        values->init();
    }
}


# EN: Write an entire borrowed packet, observing short confirmed writes.
# RU: Записать весь заимствованный кадр с учётом подтверждённых коротких записей.
writeall(fd: ref Sys->FD, bytes: array of byte)
{
    at := 0;
    while (at < len bytes) {
        n := sys->write(fd, bytes[at:], len bytes-at);
        if (n <= 0) {
            raise sys->sprint("named channel request failed: %r");
        }
        at += n;
    }
}


# EN: Start a new request at exact position zero and transmit its optional body.
# RU: Начать новый запрос в позиции ноль и передать необязательное тело.
submit(fd: ref Sys->FD, operation: int, body: array of byte)
{
    limit := Maxframe;
    if (operation == Commitcell) {
        limit += Revision;
    }
    if (fd == nil || len body > limit || sys->seek(fd, big 0, Sys->SEEKSTART) != big 0) {
        raise "invalid named channel request";
    }
    size := len body;
    header := array[Header] of byte;
    header[0] = byte operation;
    for (i := Header-1; i > 0; --i) {
        header[i] = byte size;
        size >>= 8;
    }
    writeall(fd, header);
    writeall(fd, body);
}


# EN: Read a complete acknowledgement length, sleeping only while waiting to pair.
# RU: Прочитать длину ответа целиком, ожидая только до сопоставления с другой операцией.
response(fd: ref Sys->FD, limit: int): int
{
    if (sys->seek(fd, big 0, Sys->SEEKSTART) != big 0) {
        raise sys->sprint("seek named channel reply: %r");
    }
    prefix := array[Reply] of byte;
    at := 0;
    while (at < Reply) {
        n := sys->read(fd, prefix[at:], Reply-at);
        if (n < 0 || (n == 0 && at != 0)) {
            raise sys->sprint("named channel reply failed: %r");
        }
        if (!n) {
            sys->sleep(Idlems);
        }
        at += n;
    }
    size := 0;
    for (i := 0; i < Reply; ++i) {
        size = (size << 8) | int prefix[i];
    }
    if (size < 0 || size > limit) {
        raise "invalid named channel reply length";
    }
    return size;
}


# EN: Open one independent control fid for a channel or live cell.
# RU: Открыть отдельный управляющий fid для канала либо живой ячейки.
control(): ref Sys->FD
{
    fd := sys->open("/.channels", Sys->ORDWR);
    if (fd == nil) {
        raise sys->sprint("cannot open named channel service: %r");
    }
    return fd;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
open(path: string): ref Port
{
    fd := control();
    submit(fd, Open, array of byte path);
    return ref Port(fd);
}


# EN: Read one nonempty reply frame from the current fid.
# RU: Прочитать один непустой кадр ответа из текущего fid.
readframe(fd: ref Sys->FD, limit: int): array of byte
{
    size := response(fd, limit);
    if (!size) {
        raise "empty named channel read reply";
    }
    bytes := array[size] of byte;
    at := 0;
    while (at < size) {
        n := sys->read(fd, bytes[at:], size-at);
        if (n <= 0) {
            raise sys->sprint("named channel frame failed: %r");
        }
        at += n;
    }
    return bytes;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Port.recv(port: self ref Port): array of byte
{
    submit(port.fd, Read, nil);
    return readframe(port.fd, Maxframe);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Port.send(port: self ref Port, frame: array of byte)
{
    if (!len frame) {
        raise "named channel frame is empty";
    }
    submit(port.fd, Write, frame);
    if (response(port.fd, Maxframe)) {
        raise "nonempty named channel write reply";
    }
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Port.close(port: self ref Port)
{
    port.fd = nil;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
adopt(frame: array of byte): ref Cell
{
    refkeys(frame, 0);
    fd := control();
    copy := array[len frame] of byte;
    copy[0:] = frame;
    submit(fd, Attachcell, copy[1:Token+1]);
    return ref Cell(fd, copy);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
share(value: array of byte): ref Cell
{
    if (!len value) {
        raise "named cell value is empty";
    }
    fd := control();
    submit(fd, Newcell, value);
    token := readframe(fd, Token);
    if (len token != Token) {
        raise "invalid named cell token";
    }
    frame := array[Token+1] of byte;
    frame[0] = byte Cellref;
    frame[1:] = token;
    return ref Cell(fd, frame);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.get(cell: self ref Cell): array of byte
{
    submit(cell.fd, Getcell, nil);
    frame := readframe(cell.fd, Maxframe);
    if (len cell.frame > Token+1) {
        v := codec();
        return v->encode(tablevalue(v, frame, refkeys(cell.frame, 1)));
    }
    return frame;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.set(cell: self ref Cell, value: array of byte)
{
    if (len cell.frame > Token+1) {
        writetable(ref Table(cell, refkeys(cell.frame, 1), nil), value, nil);
    } else {
        submit(cell.fd, Setcell, value);
    }
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.payload(cell: self ref Cell): array of byte
{
    if (cell.fd == nil) {
        raise "named cell lease is closed";
    }
    copy := array[len cell.frame] of byte;
    copy[0:] = cell.frame;
    return copy;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.close(cell: self ref Cell)
{
    cell.fd = nil;
    cell.frame = nil;
}


# EN: Return the initialized codec required by typed operations.
# RU: Выдать инициализированный кодек для типизированных операций.
codec(): Styxvalue
{
    if (values == nil) {
        raise "cannot load styxvalue.dis for typed named channels";
    }
    return values;
}


# EN: Load the exact reference adapter only for Modref traffic.
# RU: Загружать адаптер точных ссылок только при обмене Modref.
refcodec(): Styxmodref
{
    refs := load Styxmodref Styxmodref->PATH;
    if (refs == nil) {
        raise "cannot load styxmodref.dis for named module references";
    }
    refs->init();
    return refs;
}


# EN: Recognize the existing version-one Int32 descriptor before forwarding.
# RU: Распознать существующий дескриптор Int32 версии один перед пересылкой.
intdescriptor(bytes: array of byte): int
{
    return len bytes == Intrefbytes && int bytes[0] == 'V' && int bytes[1] == 'R' &&
        int bytes[2] == 1 && int bytes[3] <= 1 && int bytes[4] >= 128;
}


# EN: Decode one ordinary frame, attaching a cell before releasing its transfer pin.
# RU: Декодировать обычный кадр и подключить ячейку до освобождения её удержания.
decodeone(frame: array of byte): ref Message
{
    case int frame[0] {
    Cellref =>
        return ref Message.Shared(adopt(frame));
    Intref =>
        if (!intdescriptor(frame[1:])) {
            raise "invalid named Int32 descriptor";
        }
        return ref Message.Intrefdata(frame[1:]);
    Moduleref =>
        refs := refcodec();
        return ref Message.Modref(refs->adopt(frame));
    * =>
        v := codec();
        return ref Message.Data(v->decode(frame));
    }
}


# EN: Encode a borrowed ordinary message, returning a complete independent frame.
# RU: Закодировать заимствованное сообщение в отдельный полный кадр.
encodeone(message: ref Message): array of byte
{
    if (message == nil) {
        raise "missing named message";
    }
    pick item := message {
    Data =>
        v := codec();
        return v->encode(item.value);
    Shared =>
        if (item.cell == nil) {
            raise "missing named cell lease";
        }
        return item.cell.payload();
    Intrefdata =>
        if (!intdescriptor(item.descriptor)) {
            raise "invalid named Int32 descriptor";
        }
        frame := array[Intrefbytes+1] of byte;
        frame[0] = byte Intref;
        frame[1:] = item.descriptor;
        return frame;
    Modref =>
        if (item.reference == nil) {
            raise "missing named module reference";
        }
        refs := refcodec();
        Cell: import refs;
        return item.reference.payload();
    * =>
        raise "nested message envelopes are unsupported";
    }
}


# EN: Check the borrowed field's tag before opening leases or writing a vector.
# RU: Проверить тег поля до открытия аренд или записи вектора.
checkfield(frame: array of byte)
{
    if (len frame && int frame[0] == Cellref) {
        refkeys(frame, 0);
    }
    if (!len frame || int frame[0] < Snapshot || int frame[0] > Cellref || int frame[0] == Intref) {
        raise "invalid named vector field";
    }
}


# EN: Validate the complete layout, then materialize copied fields and live leases.
# RU: Проверить полную раскладку, затем создать значения и живые аренды.
decodevector(frame: array of byte): ref Message
{
    if (len frame < Vectorhead || len frame > Maxframe ||
        int frame[1] < 1 || int frame[1] > Maxvector) {
        raise "invalid named vector size";
    }
    count := int frame[1];
    frames := array[count] of array of byte;
    offset := Vectorhead;
    for (i := 0; i < count; ++i) {
        if (len frame-offset < Vectorlength) {
            raise "short named vector length";
        }
        length := 0;
        for (j := 0; j < Vectorlength; ++j) {
            length = (length << 8) | int frame[offset++];
        }
        if (length <= 0 || length > len frame-offset) {
            raise "invalid named vector extent";
        }
        frames[i] = frame[offset:offset+length];
        checkfield(frames[i]);
        offset += length;
    }
    if (offset != len frame) {
        raise "trailing data in named vector";
    }
    items := array[count] of ref Field;
    for (i = 0; i < count; ++i) {
        field := frames[i];
        if (int field[0] == Cellref) {
            items[i] = ref Field.Shared(adopt(field));
        } else {
            v := codec();
            items[i] = ref Field.Data(v->decode(field));
        }
    }
    return ref Message.Mixed(items);
}


# EN: Encode all fields before sending an ordered vector under one rendezvous.
# RU: Закодировать все поля до отправки упорядоченного вектора одной операцией.
encodevector(items: array of ref Field): array of byte
{
    count := len items;
    if (!count || count > Maxvector) {
        raise "invalid named vector count";
    }
    frames := array[count] of array of byte;
    total := Vectorhead;
    for (i := 0; i < count; ++i) {
        if (items[i] == nil) {
            raise "missing named vector field";
        }
        field: array of byte;
        pick item := items[i] {
        Data =>
            v := codec();
            field = v->encode(item.value);
        Shared =>
            if (item.cell == nil) {
                raise "missing named vector cell";
            }
            field = item.cell.payload();
        }
        checkfield(field);
        if (len field > Maxframe-Vectorlength-total) {
            raise "named vector too large";
        }
        frames[i] = field;
        total += Vectorlength + len field;
    }
    frame := array[total] of byte;
    frame[0] = byte Vector;
    frame[1] = byte count;
    offset := Vectorhead;
    for (i = 0; i < count; ++i) {
        length := len frames[i];
        for (j := Vectorlength; j > 0; --j) {
            frame[offset+j-1] = byte length;
            length >>= 8;
        }
        offset += Vectorlength;
        frame[offset:] = frames[i];
        offset += len frames[i];
    }
    return frame;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
unpack(frame: array of byte): ref Message
{
    if (!len frame || len frame > Maxframe) {
        raise "invalid named message frame";
    }
    if (int frame[0] == Vector) {
        return decodevector(frame);
    }
    if (int frame[0] == Structured) {
        return decodestructure(frame);
    }
    return decodeone(frame);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
pack(message: ref Message): array of byte
{
    if (message == nil) {
        raise "missing named message";
    }
    pick item := message {
    Mixed =>
        return encodevector(item.items);
    Structure =>
        return encodestructure(item.snapshot, item.attachments);
    * =>
        return encodeone(message);
    }
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Port.recvvalue(port: self ref Port): ref Message
{
    return unpack(port.recv());
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Port.sendvalue(port: self ref Port, message: ref Message)
{
    port.send(pack(message));
}


include "styxnamed_cell_value.b";
include "styxnamed_cell_path.b";
include "styxnamed_path_wire.b";
include "styxnamed_table.b";
include "styxnamed_table_access.b";
include "styxnamed_structured.b";
include "styxnamed_projection.b";
