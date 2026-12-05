# Copyright (c) 2026 bhgv
# EN: Stream upload data using the existing Sys file descriptors and VFS launch.
# RU: Передавать образ через дескрипторы Sys и запускать штатным маршрутом VFS.
implement Styxupload;
include "sys.m";
include "styxupload.m";
include "vfsnative.m";

# EN: Check the owner slot basename and build its mounted VFS path.
# RU: Проверить имя слота владельца и построить его путь в VFS.
slot(mount, prefix, name: string): string
{
    n := len name;
    if (len mount == 0 || mount[0] != '/' || n <= 4 || n > 31 || name[n-4:] != ".dis")
        return nil;
    for (i := 0; i < n; i++) {
        c := name[i];
        if (!(c >= '0' && c <= '9' || c >= 'A' && c <= 'Z' || c >= 'a' && c <= 'z') &&
            !(i > 0 && (c == '.' || c == '_' || c == '-')))
            return nil;
    }
    if (mount[len mount-1] != '/')
        mount += "/";
    return mount + "programs/" + prefix + name;
}

# EN: Stream exactly the declared positive extent. Release the private writer on return.
# RU: Передать ровно объявленную длину и освободить дескриптор записи при возврате.
put(mount, name: string, source: ref Sys->FD, size: big): int
{
    sys := load Sys Sys->PATH;
    path := slot(mount, ".upload.", name);
    if (source == nil || path == nil || size <= big 0 || size > big 9223372036854775799)
        return 0;
    writer := sys->open(path, Sys->OWRITE);
    if (writer == nil)
        return 0;
    width := 4;
    if (size > big 4294967295)
        width = 8;
    header := array[width] of byte;
    for (i := 0; i < width; i++)
        header[width-1-i] = byte (size >> (8*i));
    if (sys->write(writer, header, width) != width)
        return -1;
    data := array[32768] of byte;
    while (size > big 0) {
        capacity := len data;
        if (size < big capacity)
            capacity = int size;
        count := sys->read(source, data, capacity);
        if (count <= 0 || count > capacity)
            return 0;
        for (used := 0; used < count;) {
            done := sys->write(writer, data[used:count], count-used);
            if (done <= 0 || done > count-used)
                return -1;
            used += done;
        }
        size -= big count;
    }
    return 1;
}

# EN: Get the size from the same open descriptor that supplies the bytes.
# RU: Брать длину из того же открытого дескриптора, который отдаёт байты.
putfile(mount, name, path: string): int
{
    sys := load Sys Sys->PATH;
    source := sys->open(path, Sys->OREAD);
    if (source == nil)
        return 0;
    (status, info) := sys->fstat(source);
    if (status < 0 || info.mode & Sys->DMDIR)
        return 0;
    return put(mount, name, source, info.length);
}

run(mount, name: string): int
{
    path := slot(mount, nil, name);
    vfs := load Vfsnative Vfsnative->PATH;
    if (path == nil || vfs == nil)
        return 0;
    return vfs->run(path);
}
