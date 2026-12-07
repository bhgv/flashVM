# Copyright (c) 2026 bhgv
# EN: Bind named port fids and exchange complete frames over the shared service.
# RU: Подключение fid именованных портов и обмен кадрами через общую службу.

Newprivate: con 17; # Create a private queue with a UInt32 capacity.
Joinprivate: con 18; # Enrol another participant with a 24-byte token.
Leaveprivate: con 23; # Retire an enrollment with a confirmed file write.
Hexdigits: con "0123456789abcdef"; # Canonical capability display shared with ActionScript.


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
        count := size-at;
        if (count > IoChunk) {
            count = IoChunk;
        }
        n := sys->read(fd, bytes[at:at+count], count);
        if (n <= 0) {
            raise sys->sprint("named channel frame failed: %r");
        }
        at += n;
    }
    return bytes;
}


# EN: Decode the canonical capability from target before opening a file.
# RU: Разобрать канонический жетон target до открытия файла.
tokenbytes(target: string): array of byte
{
    if (len target != Token*2) {
        raise "invalid private channel token length";
    }
    bytes := array[Token] of byte;
    for (i := 0; i < len target; ++i) {
        digit := target[i];
        n := 0;
        if (digit >= '0' && digit <= '9') {
            n = digit-'0';
        } else if (digit >= 'a' && digit <= 'f') {
            n = digit-'a'+10;
        } else {
            raise "invalid private channel token digit";
        }
        if (i & 1) {
            bytes[i/2] |= byte n;
        } else {
            bytes[i/2] = byte (n << 4);
        }
    }
    return bytes;
}


# EN: Open one private record fid. The empty target creates a FIFO of slots messages.
# RU: Открыть частный fid записей. Пустой target создаёт очередь на slots сообщений.
privateport(target: string, slots, mode: int): ref RecordPort
{
    if (target != "") {
        token := tokenbytes(target);
        fd := control();
        submit(fd, Joinprivate, token);
        return ref RecordPort(fd, mode, target);
    }
    fd := control();
    submit(fd, Newprivate, integer_bytes(big slots, 4));
    token := readframe(fd, Token);
    if (len token != Token) {
        raise "invalid private channel grant";
    }
    hex := array[2*Token] of byte;
    for (i := 0; i < Token; ++i) {
        n := int token[i];
        hex[2*i] = byte Hexdigits[n >> 4];
        hex[2*i+1] = byte Hexdigits[n & 15];
    }
    return ref RecordPort(fd, mode, string hex);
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
