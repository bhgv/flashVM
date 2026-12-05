# Copyright (c) 2026 bhgv
# EN: Serve portable frame compilation on a private executable-node request.
# RU: Компилировать действия кадра по отдельному запросу исполняемого узла.

FrameCompilePath: con "/ide-compile-frame"; # Execute-only service in the desktop session.
FrameCompileVersion: con 1;                 # First version of the desktop compiler payload.
FrameCompileCapacity: con Fircompiler->MaxFrameActions+1; # Request/reply capacity including result byte.
FrameSourceLimit: con Fircompiler->MaxFrameSource;         # Source bytes before padding.
FrameCompileHeader: con 3;                   # Version followed by a big-endian source length.


# EN: Format a failure as status byte, big-endian line (0 if unknown) and UTF-8.
# RU: Выдать отказ как байт статуса, номер строки (0 если неизвестен) и UTF-8.
framecompileerror(line: int, message: string): array of byte
{
    prefix := array[] of {byte 1, byte (line >> 8), byte line};
    text := array of byte message;
    result := array[len prefix + len text] of byte;
    result[0:] = prefix;
    result[len prefix:] = text;
    return result;
}


# EN: Compile an exact source prefix from immutable request bytes. A success
# byte precedes one checked AVM1 block. No project files or timelines are touched.
# RU: Скомпилировать точный префикс исходника из неизменного запроса. За байтом
# успеха следует проверенный AVM1. Файлы проекта и таймлайн не изменяются.
compileframe(native: Fircompiler, input: array of byte): array of byte
{
    if (len input != FrameCompileCapacity || input[0] != byte FrameCompileVersion) {
        return framecompileerror(0, "Invalid frame compiler request");
    }
    count := (int input[1] << 8) | int input[2];
    if (count < 1 || count > FrameSourceLimit) {
        return framecompileerror(0, "Frame source must contain 1 to 8192 bytes");
    }
    if (native == nil) {
        return framecompileerror(0, "Frame compiler is unavailable");
    }
    (status, actions, nil, diagnostic, nil, line, nil, nil, nil, note) :=
        native->compile(Fircompiler->AS2, Fircompiler->Actions, 0,
            input[FrameCompileHeader:FrameCompileHeader+count], "");
    if (status != Fircompiler->Ok) {
        if (note != "") {
            diagnostic = note;
        }
        return framecompileerror(line, diagnostic);
    }
    if (len actions < 1 || len actions >= FrameCompileCapacity) {
        return framecompileerror(0, "Compiled frame action exceeds the reply limit");
    }
    reply := array[len actions+1] of byte;
    reply[0] = byte 0;
    reply[1:] = actions;
    return reply;
}


# EN: Own the node and compiler in a separate Dis resident. The owner returns
# a startup PID, then each approved request receives its own fid-scoped reply.
# RU: Владеть узлом и компилятором в отдельном потоке Dis. Сначала вернуть PID,
# затем отвечать на каждый принятый запрос отдельно по его fid.
serveframecompiler(control: Processctl, ready: chan of int)
{
    sys := load Sys Sys->PATH;
    (available, nil) := sys->stat("/.execctl");
    exec := load Styxexec Styxexec->PATH;
    if (available < 0 || exec == nil) {
        ready <-= 0;
        return;
    }
    Node: import exec;
    native := load Fircompiler Fircompiler->PATH;
    exec->init();
    node: ref Node;
    {
        node = exec->publish(FrameCompilePath);
    } exception {
        * => ready <-= 0; return;
    }
    ready <-= control->pid();
    for (;;) {
        request := node.recv();
        if (request == nil) {
            return;
        }
        if (len request.bytes != FrameCompileCapacity) {
            node.refuse(request);
        } else {
            node.reply(request, compileframe(native, request.bytes));
        }
    }
}


# EN: Report readiness of the independent provider or zero on startup failure.
# RU: Вернуть PID готового независимого сервиса либо ноль при ошибке запуска.
startframecompiler(control: Processctl): int
{
    ready := chan of int;
    spawn serveframecompiler(control, ready);
    return <-ready;
}
