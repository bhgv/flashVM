# Copyright (c) 2027 bhgv
# EN: Checked file snapshots and complete writes through the caller's Sys module.
# RU: Проверка снимков файлов и полная запись через модуль Sys вызывающей стороны.
implement Idefileops;
include "sys.m";
include "idefileops.m";
include "filebytes.m";


# EN: Check that the supplied path is nonempty, bounded and NUL-free before opening.
# RU: До открытия убедиться, что путь непустой, допустимой длины и без нулевых символов.
validpath(path: string): int
{
    if (path == "" || len array of byte path > 4096) {
        return 0;
    }
    for (i := 0; i < len path; i++) {
        if (path[i] == 0) {
            return 0;
        }
    }
    return 1;
}


# EN: Read a strict UTF-8 snapshot of at most limit bytes from path through sys.
# RU: Прочитать через sys снимок path размером до limit байт со строгой проверкой UTF-8.
read(sys: Sys, path: string, limit: int): (int, string)
{
    (status, bytes) := readbytes(sys, path, limit);
    if (status != Ok) {
        return (status, "");
    }
    count := len bytes;
    text := string bytes[:count];
    encoded := array of byte text;
    if (len encoded != count) {
        return (Invalid, "");
    }
    i := 0;
    if (count >= Filebytes->Block) {
        blocks := load Filebytes Filebytes->PATH;
        while (blocks != nil && i < count) {
            end := count;
            if (count - i > Filebytes->Block) {
                end = i + Filebytes->Block;
            }
            same := blocks->equal(encoded[i:end], bytes[i:end]);
            if (same < 0) {
                break;
            }
            if (!same) {
                return (Invalid, "");
            }
            i = end;
        }
    }
    for (; i < count; i++) {
        if (encoded[i] != bytes[i]) {
            return (Invalid, "");
        }
    }
    return (Ok, text);
}


# EN: Read path through sys up to limit bytes. Close the local descriptor on all exits.
# RU: Прочитать до limit байт из path через sys. Закрыть дескриптор при любом исходе.
readbytes(sys: Sys, path: string, limit: int): (int, array of byte)
{
    if (sys == nil || !validpath(path) || limit < 1) {
        return (Invalid, nil);
    }
    fd := sys->open(path, Sys->OREAD);
    if (fd == nil) {
        return (Io, nil);
    }
    # EN: Start at the actual size on the open FD, grow on short metadata
    # or streams. Probe EOF separately so the signed limit never wraps.
    # RU: Взять размер открытого файла. Для потока или роста файла расширять
    # буфер. Проверять конец отдельно, чтобы не переполнить длину массива.
    (status, info) := sys->fstat(fd);
    capacity := 0;
    if (status >= 0) {
        if (info.mode & Sys->DMDIR) {
            return (Invalid, nil);
        }
        if (info.length > big limit) {
            return (TooLarge, nil);
        }
        if (info.length > big 0) {
            capacity = int info.length;
        }
    }
    bytes := array[capacity] of byte;
    count := 0;
    probe := array[1] of byte;
    for (;;) {
        if (count == len bytes) {
            extra := sys->read(fd, probe, 1);
            if (extra < 0) {
                return (Io, nil);
            }
            if (!extra) {
                break;
            }
            if (count == limit) {
                return (TooLarge, nil);
            }
            grow := count;
            if (grow < 8192) {
                grow = 8192;
            }
            if (grow > limit - count) {
                grow = limit - count;
            }
            next := array[count+grow] of byte;
            next[0:] = bytes;
            bytes = next;
            bytes[count++] = probe[0];
            continue;
        }
        n := sys->read(fd, bytes[count:], len bytes - count);
        if (n < 0) {
            return (Io, nil);
        }
        if (n == 0) {
            break;
        }
        count += n;
    }
    return (Ok, bytes[:count]);
}



# EN: Write text to path through sys after validation. Return status as in idefileops.m.
# RU: Проверить вход и записать text в path через sys. Вернуть статус по idefileops.m.
write(sys: Sys, path: string, text: string): int
{
    if (sys == nil || !validpath(path)) {
        return Invalid;
    }
    return writebytes(sys, path, array of byte text, 0);
}


# EN: Write bytes through sys. When exclusive is one, create path only if absent.
# RU: Записать bytes через sys. При exclusive равном единице создавать только новый путь.
writebytes(sys: Sys, path: string, bytes: array of byte, exclusive: int): int
{
    if (sys == nil || !validpath(path) || (exclusive != 0 && exclusive != 1)) {
        return Invalid;
    }
    mode := Sys->OWRITE;
    if (exclusive) {
        mode |= Sys->OEXCL;
    }
    fd := sys->create(path, mode, 8r666);
    if (fd == nil) {
        return Io;
    }
    count := 0;
    while (count < len bytes) {
        n := sys->write(fd, bytes[count:], len bytes - count);
        if (n <= 0) {
            return Io;
        }
        count += n;
    }
    return Ok;
}
