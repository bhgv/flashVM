# Copyright (c) 2026 bhgv
# EN: Stage program and file uploads through regular mounted Styx descriptors.
# RU: Подготавливать загрузку программ и файлов через обычные дескрипторы Styx.
implement Styxupload;
include "sys.m";
include "styxupload.m";
include "vfsnative.m";


# EN: Check the borrowed mount and join one relative upload endpoint inside it.
# RU: Проверить маунт и присоединить относительный путь точки загрузки внутри него.
mounted(mount, relative: string): string
{
    if (len mount == 0 || mount[0] != '/') {
        return nil;
    }
    if (mount[len mount-1] != '/') {
        mount += "/";
    }
    return mount + relative;
}


# EN: Check the owner slot basename and build its mounted VFS path.
# RU: Проверить имя слота владельца и построить его путь в VFS.
slot(mount, prefix, name: string): string
{
    n := len name;
    if (n <= 4 || n > 31 || name[n-4:] != ".dis") {
        return nil;
    }
    for (i := 0; i < n; i++) {
        c := name[i];
        if (!(c >= '0' && c <= '9' || c >= 'A' && c <= 'Z' || c >= 'a' && c <= 'z') &&
            !(i > 0 && (c == '.' || c == '_' || c == '-'))) {
            return nil;
        }
    }
    return mounted(mount, "programs/" + prefix + name);
}


# EN: Write a complete header once, then stream the exact source extent and release the fid.
# RU: Один раз записать полный заголовок, передать точный объём и освободить fid.
stream(path: string, source: ref Sys->FD, size: big, header: array of byte): int
{
    sys := load Sys Sys->PATH;
    if (path == nil || (size != big 0 && source == nil)) {
        return 0;
    }
    writer := sys->open(path, Sys->OWRITE);
    if (writer == nil) {
        return 0;
    }
    if (sys->write(writer, header, len header) != len header) {
        return -1;
    }
    if (size == big 0) {
        return 1;
    }
    data := array[32768] of byte;
    while (size > big 0) {
        capacity := len data;
        if (size < big capacity) {
            capacity = int size;
        }
        count := sys->read(source, data, capacity);
        if (count <= 0 || count > capacity) {
            return 0;
        }
        for (used := 0; used < count;) {
            done := sys->write(writer, data[used:count], count-used);
            if (done <= 0 || done > count-used) {
                return -1;
            }
            used += done;
        }
        size -= big count;
    }
    return 1;
}


# EN: Encode a big-endian size in the first width bytes of the borrowed output.
# RU: Записать размер big-endian в первые width байт заимствованного буфера.
putsize(header: array of byte, width: int, size: big)
{
    for (i := 0; i < width; i++) {
        header[width-1-i] = byte (size >> (8*i));
    }
}


# EN: Keep the original program slot and its four- or eight-byte framing.
# RU: Сохранить исходный слот программы и заголовок из четырёх либо восьми байтов.
put(mount, name: string, source: ref Sys->FD, size: big): int
{
    if (size <= big 0 || size > big 9223372036854775799) {
        return 0;
    }
    width := 4;
    if (size > big 4294967295) {
        width = 8;
    }
    header := array[width] of byte;
    putsize(header, width, size);
    return stream(slot(mount, ".upload.", name), source, size, header);
}


# EN: Validate the UTF-8 byte name and size before opening the peer's ordinary RAM ingress.
# RU: Проверить байты имени UTF-8 и размер перед открытием точки загрузки файлов RAM.
putram(mount, name: string, source: ref Sys->FD, size: big): int
{
    encoded := array of byte name;
    length := len encoded;
    if (length == 0 || length > 255 || name == "." || name == ".." || name == ".upload" ||
        size < big 0 || size > big 9223372036854775807 - big (10 + length)) {
        return 0;
    }
    for (i := 0; i < length; i++) {
        c := int encoded[i];
        if (c < 32 || c == 127 || c == '/' || c == '\\') {
            return 0;
        }
    }
    header := array[10 + length] of byte;
    putsize(header, 8, size);
    header[8] = byte (length >> 8);
    header[9] = byte length;
    header[10:] = encoded;
    return stream(mounted(mount, "files/.upload"), source, size, header);
}


# EN: Measure the same VFS descriptor that supplies the bytes, then use the selected endpoint.
# RU: Определить длину того же дескриптора VFS и передать его данные выбранной службе.
putlocal(mount, name, path: string, ram: int): int
{
    sys := load Sys Sys->PATH;
    source := sys->open(path, Sys->OREAD);
    if (source == nil) {
        return 0;
    }
    (status, info) := sys->fstat(source);
    if (status < 0 || info.mode & Sys->DMDIR) {
        return 0;
    }
    if (ram) {
        return putram(mount, name, source, info.length);
    }
    return put(mount, name, source, info.length);
}


# EN: Upload a local VFS file to an existing program slot.
# RU: Загрузить локальный файл VFS в существующий слот программы.
putfile(mount, name, path: string): int
{
    return putlocal(mount, name, path, 0);
}


# EN: Upload a local VFS file to a new name in the peer's RAM directory.
# RU: Загрузить локальный файл VFS под новым именем в каталоге RAM получателя.
putramfile(mount, name, path: string): int
{
    return putlocal(mount, name, path, 1);
}


# EN: Submit the exact named program through the existing launch route.
# RU: Выполнить точный именованный образ по штатному маршруту запуска.
run(mount, name: string): int
{
    path := slot(mount, nil, name);
    vfs := load Vfsnative Vfsnative->PATH;
    if (path == nil || vfs == nil) {
        return 0;
    }
    return vfs->run(path);
}
