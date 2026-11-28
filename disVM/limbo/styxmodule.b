# Copyright (c) 2026 bhgv
# EN: Bind the shared live-load control and read bounded public descriptions.
# RU: Привязка общего управления живой загрузкой и чтение открытых описаний.
implement Styxmodule;
include "sys.m";
include "styxmodule.m";

sys: Sys; # Owner-local system module after initialization.
Service: con "/.dis-load/"; # Shared live loader directory.
InfoFile: con "/.module-info"; # Read-only public declaration.
InfoLimit: con 256*1024; # Maximum metadata size in bytes.
ImagePathLimit: con 1024; # Maximum UTF-8 byte count of an image path.
GenerationSize: con 8; # Exact lowercase hexadecimal generation width.
Wait: con 4000; # Milliseconds to wait after submitting a load.
ReadBits: con 8r444; # At least one read bit on metadata and module directories.
WriteBits: con 8r222; # Metadata accepts no writes.
ExecuteBits: con 8r111; # Required for directories and forbidden for metadata.


# EN/RU: See styxmodule.m. / См. styxmodule.m.
init()
{
    sys = load Sys Sys->PATH;
}


# EN: Check each component of a borrowed relative path before a write.
# RU: Проверить каждый компонент заимствованного относительного пути до записи.
valid(image: string): int
{
    if (len image <= 4 || image[len image-4:] != ".dis") {
        return 0;
    }
    (count, parts) := sys->tokenize(image, "/");
    if (count == 0 || image[0] == '/') {
        return 0;
    }
    length := count-1;
    for (; parts != nil; parts = tl parts) {
        part := hd parts;
        if (part == "." || part == "..") {
            return 0;
        }
        length += len part;
    }
    return length == len image;
}


# EN: Poll the exact acknowledged request until it returns a complete generation.
# RU: Опросить подтверждённый запрос до получения полного номера поколения.
generation(request: ref Sys->FD): string
{
    bytes := array[GenerationSize] of byte;
    at := 0;
    start := sys->millisec();
    while (at < len bytes && sys->millisec()-start < Wait) {
        count := sys->read(request, bytes[at:], len bytes-at);
        if (count < 0 || count > len bytes-at) {
            raise sys->sprint("read Dis module generation: %r");
        }
        at += count;
        if (count == 0) {
            sys->sleep(10);
        }
    }
    if (at != len bytes) {
        raise "Dis module generation timed out";
    }
    nonzero := 0;
    for (i := 0; i < len bytes; ++i) {
        digit := int bytes[i];
        if ((digit < '0' || digit > '9') && (digit < 'a' || digit > 'f')) {
            raise "invalid Dis module generation";
        }
        nonzero |= digit != '0';
    }
    if (!nonzero) {
        raise "invalid Dis module generation";
    }
    return string bytes;
}


# EN/RU: See styxmodule.m. / См. styxmodule.m.
bind(mount, image: string): ref Held
{
    if (sys == nil || mount == nil || len mount == 0 || mount[0] != '/' || !valid(image)) {
        raise "invalid live Dis mount or image";
    }
    encoded := array of byte image;
    if (len encoded > ImagePathLimit) {
        raise "Dis image path is too long";
    }
    for (i := 0; i < len encoded; ++i) {
        if (int encoded[i] < 32 || int encoded[i] == 127) {
            raise "invalid byte in Dis image path";
        }
    }
    if (mount[len mount-1] == '/') {
        mount = mount[:len mount-1];
    }
    control := mount + Service;
    request := sys->open(control + "open", Sys->ORDWR);
    if (request == nil || sys->write(request, encoded, len encoded) != len encoded) {
        raise sys->sprint("submit live Dis module: %r");
    }
    directory := control + generation(request);
    (ok, info) := sys->stat(directory);
    if (ok < 0 || !(info.mode & Sys->DMDIR) || !(info.mode & ReadBits) || !(info.mode & ExecuteBits)) {
        raise "unavailable Dis module generation";
    }
    return ref Held(directory, request);
}


# EN/RU: See styxmodule.m. / См. styxmodule.m.
readinfo(directory: string): array of byte
{
    if (sys == nil || directory == nil || len directory == 0) {
        raise "invalid Dis module directory";
    }
    fd := sys->open(directory + InfoFile, Sys->OREAD);
    if (fd == nil) {
        return nil;
    }
    (ok, info) := sys->fstat(fd);
    if (ok < 0 || info.length <= big 0 || info.length > big InfoLimit ||
        !(info.mode & ReadBits) || info.mode & (Sys->DMDIR | WriteBits | ExecuteBits)) {
        raise "invalid Dis module description attributes";
    }
    bytes := array[int info.length] of byte;
    extra := array[1] of byte;
    if (sys->readn(fd, bytes, len bytes) != len bytes || sys->read(fd, extra, len extra) != 0) {
        raise sys->sprint("read Dis module description: %r");
    }
    return bytes;
}


# EN/RU: See styxmodule.m. / См. styxmodule.m.
Held.description(held: self ref Held): array of byte
{
    if (held == nil || held.request == nil) {
        raise "Dis module binding is closed";
    }
    return readinfo(held.directory);
}


# EN/RU: See styxmodule.m. / См. styxmodule.m.
Held.close(held: self ref Held)
{
    if (held != nil) {
        held.request = nil;
        held.directory = nil;
    }
}
