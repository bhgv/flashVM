# Copyright (c) 2026 bhgv
# EN: Adapt an explicitly selected paired FlashVM control file to the typed debugger.
# RU: Подключить явно выбранный файл управления FlashVM к типизированному отладчику.


# EN: Exchange one complete command on a fresh fid.
# RU: Передать одну полную команду через новый fid.
flashcommand(path, command: string): int
{
    fd := sys->open(path, Sys->OWRITE);
    bytes := array of byte (command + "\n");
    return fd != nil && sys->write(fd, bytes, len bytes) == len bytes;
}


# EN: Borrow one counted key from the immutable state response.
# RU: Взять значение ключа из неизменяемого снимка состояния.
flashfield(rows: list of string, key: string): string
{
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (len row >= len key && row[0:len key] == key) {
            return row[len key:];
        }
    }
    return "";
}


# EN: Read one bounded immutable snapshot from a fresh fid.
# RU: Прочитать один ограниченный неизменяемый снимок из нового fid.
flashrows(path: string): list of string
{
    fd := sys->open(path, Sys->OREAD);
    bytes := array[8192] of byte;
    if (fd == nil || (size := sys->readn(fd, bytes, len bytes)) <= 0) {
        return nil;
    }
    (nil, rows) := sys->tokenize(string bytes[0:size], "\n");
    return rows;
}


# EN: Attach to an existing debugger stop or arm a newly selected movie.
# RU: Подключиться к уже остановленной VM или взвести отладчик выбранного фильма.
flashattach(path: string): int
{
    rows := flashrows(path);
    state := flashfield(rows, "debug.state=");
    return state == "stopped" || state == "armed" || (rows != nil && flashcommand(path, "debug"));
}


# EN: Reopen the advertised snapshot and render the copied location and values.
# RU: Открыть снимок заново и показать скопированную позицию и значения.
flashinspect(endpoint: ref Endpoint, path: string, view: ref Reply, poll: int)
{
    rows := flashrows(path);
    if (rows == nil) {
        endpoint.stop = nil;
        view.status = Refused;
        view.attached = 0;
        view.capabilities = 0;
        view.source = "FlashVM state is unavailable.";
        return;
    }
    state := flashfield(rows, "debug.state=");
    endpoint.stop = flashfield(rows, "debug.stop=");
    endpoint.offset = flashfield(rows, "debug.offset=");
    endpoint.function = flashfield(rows, "debug.function=");
    status := flashfield(rows, "state=");
    view.source = "FlashVM " + status;
    stopped := state == "stopped" && decimal(endpoint.stop);
    if (!stopped) {
        endpoint.stop = nil;
    }
    observed := status + "/" + endpoint.stop;
    if (poll && endpoint.observed == observed) {
        view.changed = 0;
        return;
    }
    endpoint.observed = observed;
    if (!stopped) {
        return;
    }
    source := flashfield(rows, "debug.source=");
    if (source != "") {
        view.source += "\n" + source + ":" + flashfield(rows, "debug.line=");
    }
    function := endpoint.function;
    if (function == "") {
        function = "<root>";
    }
    view.source += "\n" + function + " @" + endpoint.offset;
    watch := ref Watch(nil, flashfield(rows, "debug.watch.partial=") == "1", nil);
    authored := flashfield(rows, "debug.source.hex=");
    line := flashfield(rows, "debug.line=");
    if (authored != "" && decimal(line) && int line > 0) {
        sourcepath := flashsourcepath(symbolunhex(authored));
        if (sourcepath != "") {
            named := flashfield(rows, "debug.function.hex=");
            if (named == "") {
                named = "-";
            }
            watch.symbols = line + " 0 " + symbolhex(sourcepath) + " " + named + " avm1";
        }
    }
    for (; rows != nil; rows = tl rows) {
        row := hd rows;
        if (len row >= 12 && row[0:12] == "debug.frame.") {
            view.stack += row[12:] + "\n";
        } else if (len row >= 12 && row[0:12] == "debug.local.") {
            view.data += row[12:] + "\n";
        } else if (len row >= 12 && row[0:12] == "debug.watch=") {
            if (watch.rows != "") {
                watch.rows += ";";
            }
            watch.rows += row[12:];
        }
    }
    view.watch = watch;
}


# EN: Resolve an exact authored SWD name, then the matching file in this workspace.
# RU: Разрешить точное имя из SWD, затем соответствующий файл в рабочей области.
flashsourcepath(name: string): string
{
    for (index := 0; index < len name; ++index) {
        if (name[index] == '\\') {
            name[index] = '/';
        }
    }
    path := symbolsource(name, "/");
    if (path == "" && symbolbase(name) < len name) {
        path = symbolsource("/" + name[symbolbase(name):], "/");
    }
    return path;
}


# EN: Admit an optional bytecode coordinate without forwarding extra commands.
# RU: Проверить необязательное смещение байткода без передачи лишних команд.
flashpoint(point: string): int
{
    if (len point > 148) {
        return 0;
    }
    for (at := 0; at < len point && point[at] != ' '; ++at) {
    }
    if (!decimal(point[:at])) {
        return 0;
    }
    for (; at < len point; ++at) {
        if (point[at] < ' ' || point[at] >= 127) {
            return 0;
        }
    }
    return 1;
}


# EN: Resume the last observed stop or change a checked bytecode breakpoint.
# RU: Продолжить последнюю увиденную остановку либо изменить проверенную точку.
flashcontrol(endpoint: ref Endpoint, path: string, operation: int, point: string): int
{
    command := "";
    case operation {
    Pause =>
        command = "interrupt";
    Continue =>
        command = "start";
        if (endpoint.stop != nil) {
            command = "continue " + endpoint.stop;
        }
    Step or Next =>
        if (endpoint.stop == nil) {
            return Refused;
        }
        command = "step " + endpoint.stop;
        if (operation == Next) {
            command = "next " + endpoint.stop;
        }
    Break or Clear =>
        if (point == "") {
            point = endpoint.offset;
            if (point != "" && endpoint.function != "") {
                point += " " + endpoint.function;
            }
        }
        if (!flashpoint(point)) {
            return Invalid;
        }
        command = "break " + point;
        if (operation == Clear) {
            command = "clear " + point;
        }
    * =>
        return Unsupported;
    }
    if (!flashcommand(path, command)) {
        return Refused;
    }
    return Ok;
}
