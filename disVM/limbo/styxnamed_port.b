# Copyright (c) 2026 bhgv
# EN: Bind named port fids and exchange complete frames over the shared service.
# RU: Подключение fid именованных портов и обмен кадрами через общую службу.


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
openbuffered(path: string, slots: int): ref Port
{
    record := openrecord(path, slots, MixedRecords);
    record.port.counted = 1;
    return record.port;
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
    wire := readframe(port.fd, Maxframe);
    if (!port.counted) {
        return wire;
    }
    record := srecord(wire);
    if (record.tagId == big RecordVector || record.tagId == big RecordStructure) {
        codec := recordcodec();
        return codec->srecordcontainer(wire, 0);
    }
    if (record.tagId < big Snapshot || record.tagId > big Structured) {
        raise "record has no counted typed projection";
    }
    bytes := array[1+record.bodySize] of byte;
    bytes[0] = byte int record.tagId;
    bytes[1:] = record.wire[len record.wire-record.bodySize:];
    return bytes;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Port.send(port: self ref Port, frame: array of byte)
{
    if (!len frame) {
        raise "named channel frame is empty";
    }
    if (port.counted) {
        codec := recordcodec();
        if (frame[0] == byte Vector || frame[0] == byte Structured) {
            frame = codec->srecordcontainer(frame, 1);
        } else {
            frame = codec->srecordpack(big int frame[0], frame[1:]);
        }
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
stats(): string
{
    fd := control();
    submit(fd, Readstats, nil);
    return string readframe(fd, Maxframe);
}
