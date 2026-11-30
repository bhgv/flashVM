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
stats(): string
{
    fd := control();
    submit(fd, Readstats, nil);
    return string readframe(fd, Maxframe);
}
