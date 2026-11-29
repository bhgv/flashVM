# Copyright (c) 2026 bhgv
# EN: Use an SDK-owned export fid from Limbo, with no mount path or cwd dependency.
# RU: Работа с удерживаемым SDK экспортом из Limbo независимо от пути маунта и cwd.
implement Styxmodref;
include "sys.m";
include "styxmodref.m";

sys: Sys; # System operations loaded once before concurrent use.
Capture, Adopt, Capturelocal, Capturetyped, Capturelocaltyped: con iota+1; # First-write commands from styxrpc/module_ref_port.h.
Frameshift: con 4; # Descriptor reads start here for every scalar kind.
Maxpath: con 1024; # Maximum counted path bytes.
Kindat: con 4; # Named tag followed by magic, version and flags.
Maxframe: con 1+28+Maxpath; # Named tag and SDK module reference wire capacity.


# EN/RU: See styxmodref.m. / См. styxmodref.m.
init()
{
    sys = load Sys Sys->PATH;
}


# EN: Submit one complete initial command on an independent binding descriptor.
# RU: Передать полную начальную команду через независимый дескриптор привязки.
bindref(command: array of byte, kind: int): ref Cell
{
    if (sys == nil) {
        raise "initialize Styxmodref before opening references";
    }
    fd := sys->open("/.varref", Sys->ORDWR);
    if (fd == nil || sys->write(fd, command, len command) != len command) {
        raise sys->sprint("open paired module reference: %r");
    }
    return ref Cell(fd, kind);
}


# EN: Bind the exact path with the selected owner's capture command.
# RU: Привязать точный путь командой захвата выбранного владельца.
captureat(path: string, writable, operation, kind: int): ref Cell
{
    if (path == nil || writable < 0 || writable > 1 || kind < Int || kind > String) {
        raise "invalid module export path or mode";
    }
    bytes := array of byte path;
    if (len bytes > Maxpath) {
        raise "module export path is too long";
    }
    prefix := 2;
    if (operation == Capturetyped || operation == Capturelocaltyped) {
        ++prefix;
    }
    command := array[prefix+len bytes] of byte;
    command[0] = byte operation;
    command[1] = byte writable;
    if (prefix == 3) {
        command[2] = byte kind;
    }
    command[prefix:] = bytes;
    return bindref(command, kind);
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
capture(path: string, writable: int): ref Cell
{
    return captureat(path, writable, Capture, Int);
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
capturelocal(path: string, writable: int): ref Cell
{
    return captureat(path, writable, Capturelocal, Int);
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
capturetyped(path: string, writable, kind: int): ref Cell
{
    return captureat(path, writable, Capturetyped, kind);
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
capturelocaltyped(path: string, writable, kind: int): ref Cell
{
    return captureat(path, writable, Capturelocaltyped, kind);
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
adopt(frame: array of byte): ref Cell
{
    if (len frame <= Kindat || len frame > Maxframe) {
        raise "invalid module reference frame";
    }
    command := array[1+len frame] of byte;
    command[0] = byte Adopt;
    command[1:] = frame;
    return bindref(command, (int frame[Kindat] >> 2) & 3);
}


# EN: Select the value or payload position. Serialize all operations on one cell.
# RU: Выбрать позицию значения или дескриптора. Операции одного cell выполняются последовательно.
position(cell: ref Cell, offset: big): ref Sys->FD
{
    if (cell == nil || cell.fd == nil || sys->seek(cell.fd, offset, Sys->SEEKSTART) != offset) {
        raise "module reference file is closed or unavailable";
    }
    return cell.fd;
}


# EN: Verify the method's scalar kind before issuing any positioned I/O.
# RU: Проверить тип скаляра метода до позиционного ввода-вывода.
typedfd(cell: ref Cell, kind: int): ref Sys->FD
{
    if (cell == nil || cell.kind != kind) {
        raise "incorrect scalar type for paired module reference";
    }
    return position(cell, big 0);
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
Cell.read(cell: self ref Cell): int
{
    fd := typedfd(cell, Int);
    bytes := array[4] of byte;
    if (sys->read(fd, bytes, len bytes) != len bytes) {
        raise sys->sprint("read paired module reference: %r");
    }
    value := int bytes[0];
    if (value >= 128) {
        value -= 256;
    }
    for (i := 1; i < len bytes; ++i) {
        value = value * 256 + int bytes[i];
    }
    return value;
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
Cell.write(cell: self ref Cell, value: int)
{
    fd := typedfd(cell, Int);
    bytes := array[] of {byte (value >> 24), byte (value >> 16), byte (value >> 8), byte value};
    if (sys->write(fd, bytes, len bytes) != len bytes) {
        raise sys->sprint("write paired module reference: %r");
    }
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
Cell.readbig(cell: self ref Cell): big
{
    fd := typedfd(cell, Big);
    bytes := array[Bigbytes] of byte;
    if (sys->read(fd, bytes, len bytes) != len bytes) {
        raise sys->sprint("read paired big reference: %r");
    }
    return bigword(bytes);
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
Cell.writebig(cell: self ref Cell, value: big)
{
    fd := typedfd(cell, Big);
    bytes := array[Bigbytes] of byte;
    putbig(bytes, value);
    if (sys->write(fd, bytes, len bytes) != len bytes) {
        raise sys->sprint("write paired big reference: %r");
    }
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
Cell.readstring(cell: self ref Cell): string
{
    fd := typedfd(cell, String);
    bytes := array[Textbytes] of byte;
    size := sys->read(fd, bytes, len bytes);
    if (size < Textheader) {
        raise sys->sprint("read paired string reference: %r");
    }
    (ok, result) := textword(bytes[:size]);
    if (!ok) {
        raise "invalid string reference reply";
    }
    return result;
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
Cell.writestring(cell: self ref Cell, value: string)
{
    fd := typedfd(cell, String);
    bytes := array[Textbytes] of byte;
    size := puttext(bytes, value);
    if (!size || sys->write(fd, bytes, size) != size) {
        raise sys->sprint("write paired string reference: %r");
    }
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
Cell.payload(cell: self ref Cell): array of byte
{
    fd := position(cell, big Frameshift);
    bytes := array[Maxframe] of byte;
    size := sys->read(fd, bytes, len bytes);
    if (size <= 0) {
        raise sys->sprint("read paired module reference frame: %r");
    }
    return bytes[:size];
}


# EN/RU: See styxmodref.m. / См. styxmodref.m.
Cell.close(cell: self ref Cell)
{
    cell.fd = nil;
}


include "styxmodref_value.b";
