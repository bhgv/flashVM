# Copyright (c) 2026 bhgv
# EN: Read and save desktop debugger state through a private typed file request.
# RU: Читать и сохранять состояние отладки через отдельный типизированный файловый запрос.

DebugStateNode: con "/ide-debug-state"; # Worker request node in the IDE workspace.
DebugStateLimit: con 65000;            # Counted record bytes below the Styx execute capacity.
DebugStateHeader: con "flashvm-debug-state 1\n"; # On-disk format and version.


# EN: Write a complete new state beside its destination and publish it by rename.
# RU: Записать новое состояние рядом с назначением и опубликовать переименованием.
writedebugstate(sys: Sys, files: Idefileops, path: string, data: array of byte, serial: string): int
{
    staging := chooserjoin(chooserdir(path), ".flashvm-debug-" + serial);
    if (files->writebytes(sys, staging, data, 1) != files->Ok) {
        return 0;
    }
    directory := sys->nulldir;
    directory.name = path[len chooserdir(path):];
    if (directory.name[0] == '/') {
        directory.name = directory.name[1:];
    }
    if (sys->wstat(staging, directory) == 0) {
        return 1;
    }
    sys->remove(staging);
    return 0;
}


# EN: Decode the operation, padded UTF-8 path and terminated record. Return a
# one-byte status followed by the loaded record on successful reads.
# RU: Декодировать операцию, путь UTF-8 и запись с признаком конца. При чтении
# вернуть байт результата и содержимое записи.
debugstatefile(sys: Sys, files: Idefileops, input: array of byte, serial: string): array of byte
{
    failure := array[] of {byte 1};
    if (len input < 4 || len input > 65520) {
        return failure;
    }
    end := 1;
    while (end < len input && end <= 1024 && input[end] != byte '\n') {
        end++;
    }
    if (end == len input || end > 1024 || input[1] != byte '/') {
        return failure;
    }
    path := string input[1:end];
    if (len path < 11 || path[len path - 9:] != ".fvmdebug") {
        return failure;
    }
    data: array of byte;
    status: int;
    case int input[0] {
    'L' =>
        (status, data) = files->readbytes(sys, path, DebugStateLimit);
        if (status != files->Ok) {
            return failure;
        }
        required := len data + 1;
        if (required > len input) {
            return array[] of {byte 2, byte (required >> 8), byte required};
        }
    'S' =>
        start := end + 1;
        end = start;
        while (end < len input && input[end] != byte 0) {
            end++;
        }
        if (end - start > DebugStateLimit) {
            return failure;
        }
        data = input[start:end];
    * =>
        return failure;
    }
    header := array of byte DebugStateHeader;
    if (len data <= len header || string data[:len header] != DebugStateHeader ||
        data[len data - 2] != byte 'E' || data[len data - 1] != byte '\n') {
        return failure;
    }
    if (input[0] == byte 'S') {
        if (writedebugstate(sys, files, path, data, serial)) {
            return array[] of {byte 0};
        }
        return failure;
    }
    reply := array[len data + 1] of byte;
    reply[0] = byte 0;
    reply[1:] = data;
    return reply;
}


# EN: Own local state-file I/O in one resident after publishing its request node.
# RU: Владеть вводом-выводом снимков в отдельном процессе после публикации узла.
servedebugstate(control: Processctl, ready: chan of int)
{
    sys := load Sys Sys->PATH;
    files := load Idefileops Idefileops->PATH;
    exec := load Styxexec Styxexec->PATH;
    (available, nil) := sys->stat("/.execctl");
    if (available < 0 || files == nil || exec == nil) {
        ready <-= 0;
        return;
    }
    Node: import exec;
    node: ref Node;
    exec->init();
    {
        node = exec->publish(DebugStateNode);
    } exception {
        * => ready <-= 0; return;
    }
    pid := control->pid();
    ready <-= pid;
    for (serial := 1;; serial++) {
        request := node.recv();
        if (request == nil) {
            return;
        }
        reply := debugstatefile(sys, files, request.bytes, string pid + "-" + string serial);
        node.reply(request, reply);
    }
}


# EN: Return the publishing resident's PID, or zero when no node is available.
# RU: Вернуть PID процесса публикации либо ноль, если узел недоступен.
startdebugstate(control: Processctl): int
{
    ready := chan of int;
    spawn servedebugstate(control, ready);
    return <-ready;
}
