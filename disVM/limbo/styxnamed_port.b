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


# EN: Read one nonempty frame, allowing a named receive to retain its exact pending reply on migration.
# RU: Прочитать непустой кадр, позволяя именованному приёму сохранить ожидающий ответ при переносе.
readreply(fd: ref Sys->FD, limit, resumable: int): array of byte
{
    size := replyheader(fd, limit, resumable);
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


# EN: Read the frame produced by an ordinary submitted request.
# RU: Прочитать кадр, полученный в ответ на обычный запрос.
readframe(fd: ref Sys->FD, limit: int): array of byte
{
    return readreply(fd, limit, 0);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
stats(): string
{
    fd := control();
    submit(fd, Readstats, nil);
    return string readframe(fd, Maxframe);
}
