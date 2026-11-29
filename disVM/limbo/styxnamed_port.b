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
open(path: string): ref Port
{
    fd := control();
    submit(fd, Open, array of byte path);
    return ref Port(fd);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
openbuffered(path: string, slots: int): ref Port
{
    if (slots < 1 || slots > Maxslots) {
        raise "invalid named channel capacity";
    }
    name := array of byte path;
    body := array[1+len name] of byte;
    body[0] = byte slots;
    body[1:] = name;
    fd := control();
    submit(fd, Openbuffered, body);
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
