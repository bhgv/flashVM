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
    return state == "stopped" || state == "armed" || state == "gone" ||
        (rows != nil && flashcommand(path, "debug"));
}


# EN: Reopen the advertised snapshot and render the copied location and values.
# RU: Открыть снимок заново и показать скопированную позицию и значения.
flashinspect(endpoint: ref Endpoint, path: string, view: ref Reply, poll: int)
{
    rows := flashrows(path);
    if (rows == nil) {
        endpoint.stop = nil;
        endpoint.linecontrol = 0;
        endpoint.finishcontrol = 0;
        endpoint.sourceline = nil;
        endpoint.sourcelabel = nil;
        endpoint.taskid = nil;
        endpoint.tasks = nil;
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
    endpoint.linecontrol = flashfield(rows, "debug.line.control=") == "1";
    endpoint.finishcontrol = flashfield(rows, "debug.finish.control=") == "1";
    status := flashfield(rows, "state=");
    view.source = "FlashVM " + status;
    view.taskid = flashfield(rows, "debug.target=");
    image := flashfield(rows, "debug.image=");
    if ((view.taskid == "" || view.taskid == "0") && decimal(image) &&
        (endpoint.sourceepoch != image || endpoint.taskid != view.taskid)) {
        view.catalog = flashcatalog(path, image);
        if (view.catalog != nil) {
            endpoint.sourceepoch = image;
        }
    }
    if (view.taskid != "" && view.taskid != "0") {
        view.source = "FlashVM task " + view.taskid;
        if (state == "gone") {
            view.source += " finished.";
            view.capabilities = 0;
        }
    }
    stopped := state == "stopped" && decimal(endpoint.stop);
    if (!stopped) {
        endpoint.stop = nil;
    }
    authored := flashfield(rows, "debug.source.hex=");
    line := flashfield(rows, "debug.line=");
    endpoint.sourceline = nil;
    endpoint.sourcelabel = nil;
    if (stopped && authored != "" && decimal(line) && big line > big 0) {
        endpoint.sourceline = line;
        endpoint.sourcelabel = authored;
    }
    if (view.taskid != "" && view.taskid != "0" && endpoint.sourceline == nil) {
        view.capabilities &= ~CanBreak;
    }
    for (fields := rows; fields != nil; fields = tl fields) {
        row := hd fields;
        if (len row > 12 && row[:12] == "debug.point=") {
            view.points += row[12:] + "\n";
        } else if (len row > 11 && row[:11] == "debug.task=") {
            view.tasks += row[11:] + "\n";
        }
    }
    view.pointpartial = flashfield(rows, "debug.points.partial=") == "1";
    if (view.pointpartial) {
        view.source += "\nSome breakpoint markers are outside the status snapshot.";
    }
    observed := status + "/" + endpoint.stop;
    if (poll && endpoint.observed == observed && endpoint.points == view.points &&
        endpoint.pointpartial == view.pointpartial && endpoint.taskid == view.taskid &&
        endpoint.tasks == view.tasks && view.catalog == nil) {
        view.changed = 0;
        return;
    }
    endpoint.observed = observed;
    endpoint.points = view.points;
    endpoint.pointpartial = view.pointpartial;
    endpoint.taskid = view.taskid;
    endpoint.tasks = view.tasks;
    if (!stopped) {
        return;
    }
    source := symbolunhex(authored);
    if (source == "") {
        source = flashfield(rows, "debug.source=");
    }
    if (source != "") {
        view.source += "\n" + source + ":" + flashfield(rows, "debug.line=");
    }
    function := endpoint.function;
    if (function == "") {
        function = "<root>";
    }
    view.source += "\n" + function + " @" + endpoint.offset;
    watch := ref Watch(nil, flashfield(rows, "debug.watch.partial=") == "1", nil, nil, nil, nil, 0, nil);
    if (flashfield(rows, "debug.watch.control=") == "1") {
        watch.stop = endpoint.stop;
    }
    if (endpoint.sourceline != nil) {
        sourcepath := flashcatalogpath(symbolunhex(authored));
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
        } else if (len row == 25 && row[:21] == "debug.watch.complete=") {
            if (watch.rows != "") {
                watch.rows += ";";
            }
            watch.rows += "!" + row[21:];
        }
    }
    view.watch = watch;
}


# EN: Read an explicit page on the selected Flash stop and accept only its exact echo.
# RU: Прочитать страницу выбранной остановки Flash и принять только точное эхо запроса.
flashwatchpage(endpoint: ref Endpoint, point: string, result: ref Reply)
{
    result.status = Invalid;
    if (len point > 96) {
        return;
    }
    (count, words) := sys->tokenize(point, " ");
    if (count != 4) {
        return;
    }
    for (fields := words; fields != nil; fields = tl fields) {
        if (!decimal(hd fields)) {
            return;
        }
    }
    watch := ref Watch(nil, 0, nil, nil, point + " 0 -1\t", nil, 0, nil);
    result.watch = watch;
    result.status = Stale;
    if (endpoint == nil || endpoint.taskid != hd words || endpoint.stop != hd tl words) {
        return;
    }
    pick route := endpoint.target {
    Flash =>
        result.status = Refused;
        if (!flashcommand(route.state, "watch-page " + point)) {
            return;
        }
        page := flashfield(flashrows(route.state), "debug.watch.page=");
        if (len page > len point + 1 && page[:len point + 1] == point + " ") {
            watch.page = page;
            result.status = Ok;
        }
    Dis =>
        result.status = Unsupported;
    }
}


# EN: Resolve an exact authored SWD name, then the matching file in this workspace.
# RU: Разрешить точное имя из SWD, затем соответствующий файл в рабочей области.
flashsourcepath(name: string): string
{
    if (len name >= 6 && name[:6] == "/.swd/") {
        return "";
    }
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


# EN: Convert a copied IDE source coordinate to one delimited .state argument.
# RU: Преобразовать копию координаты исходника IDE в один аргумент .state.
flashsourcepoint(point: string): string
{
    for (at := 5; at < len point && point[at] != ' '; ++at) {
    }
    if (at + 1 >= len point || !decimal(point[5:at]) || big point[5:at] <= big 0) {
        return nil;
    }
    path := array of byte point[at+1:];
    if (len path > 256) {
        return nil;
    }
    return point[5:at] + " " + symbolhex(point[at+1:]);
}


# EN: Resume the last observed stop or change a checked bytecode breakpoint.
# RU: Продолжить последнюю увиденную остановку либо изменить проверенную точку.
flashcontrol(endpoint: ref Endpoint, path: string, operation: int, point: string): int
{
    command := "";
    case operation {
    SelectTask =>
        if (endpoint.taskid == nil) {
            return Unsupported;
        }
        if (!decimal(point)) {
            return Invalid;
        }
        command = "task " + point;
    PauseAll =>
        command = "pause-all";
    ContinueAll =>
        command = "continue-all";
    Pause =>
        command = "interrupt";
        if (endpoint.taskid != nil) {
            command = "interrupt-task " + endpoint.taskid;
        }
    Continue =>
        command = "start";
        if (endpoint.stop != nil) {
            command = "continue " + endpoint.stop;
        } else if (endpoint.taskid != nil && endpoint.taskid != "0") {
            return Refused;
        }
    Step or Next or Finish =>
        if (operation == Finish && !endpoint.finishcontrol) {
            return Unsupported;
        }
        if (endpoint.stop == nil) {
            return Refused;
        }
        verb := "step";
        if (operation == Next) {
            verb = "next";
        } else if (operation == Finish) {
            verb = "finish";
        }
        if (endpoint.linecontrol && endpoint.sourceline != nil) {
            verb += "-line";
        }
        command = verb + " " + endpoint.stop;
    Break or Clear =>
        worker := endpoint.taskid != nil && endpoint.taskid != "0";
        verb := "break";
        if (operation == Clear) {
            verb = "clear";
        }
        if (len point >= 3 && point[:3] == "if ") {
            for (separator := 3; separator < len point && point[separator] != '\t'; ++separator) {
            }
            if (!endpoint.linecontrol || operation != Break || separator+1 >= len point) {
                return Invalid;
            }
            coordinate := flashsourcepoint("line " + point[3:separator]);
            expression := point[separator+1:];
            if (coordinate == "" || len array of byte expression > 256) {
                return Invalid;
            }
            command = "break-line-if " + coordinate + " " + symbolhex(expression);
        } else if (len point >= 5 && point[:5] == "line ") {
            if (!endpoint.linecontrol) {
                return Unsupported;
            }
            point = flashsourcepoint(point);
            if (point == "") {
                return Invalid;
            }
            command = verb + "-line " + point;
        } else if (point == "" && endpoint.linecontrol && endpoint.sourceline != nil) {
            command = verb + "-line " + endpoint.sourceline + " " + endpoint.sourcelabel;
        } else if (worker) {
            return Unsupported;
        } else {
            if (point == "") {
                point = endpoint.offset;
                if (point != "" && endpoint.function != "") {
                    point += " " + endpoint.function;
                }
            }
            if (!flashpoint(point)) {
                return Invalid;
            }
            command = verb + " " + point;
        }
    * =>
        return Unsupported;
    }
    if (!flashcommand(path, command)) {
        return Refused;
    }
    return Ok;
}
