# Copyright (c) 2026 bhgv
# EN: Read bounded native debugger replies over a delegated descriptor pair.
# RU: Читать ограниченные ответы нативного отладчика по выданным дескрипторам.


# EN: Decode UTF-8 only after collecting the complete response to one command.
# RU: Декодировать UTF-8 после чтения полного ответа на одну команду.
disrpc(endpoint: ref Endpoint, commands, results: ref Sys->FD, command: string): string
{
    if (endpoint.token != nil) {
        command = "@" + endpoint.token + " " + command;
    }
    bytes := array of byte (command + "\n");
    if (sys->write(commands, bytes, len bytes) != len bytes) {
        return nil;
    }
    data := array[4096] of byte;
    waits := 0;
    for (used := 0; used < len data;) {
        count := sys->read(results, data[used:], len data - used);
        if (count < 0 && waits < 200 && sys->sprint("%r") == "native input temporarily unavailable") {
            ++waits;
            sys->sleep(10);
            continue;
        }
        if (count <= 0) {
            return nil;
        }
        for (at := used; at < used + count; ++at) {
            if (data[at] == byte '\n') {
                if (at + 1 != used + count) {
                    return nil;
                }
                return string data[:at];
            }
        }
        used += count;
    }
    return nil;
}


# EN: Read one scalar from the debugger's bounded JSON reply.
# RU: Прочитать скаляр из ограниченного JSON-ответа отладчика.
disfield(text, key: string): string
{
    prefix := "\"" + key + "\":";
    for (at := 0; at + len prefix <= len text; ++at) {
        if (text[at:at+len prefix] != prefix || (at != 1 && text[at-1] != ',')) {
            continue;
        }
        start := at + len prefix;
        if (start == len text) {
            return "";
        }
        if (text[start] == '"') {
            for (end := start+1; end < len text; ++end) {
                if (text[end] == '"') {
                    return text[start+1:end];
                }
                if (text[end] == '\\') {
                    ++end;
                }
            }
        } else {
            for (end := start; end < len text; ++end) {
                if (text[end] == ',' || text[end] == '}') {
                    return text[start:end];
                }
            }
        }
        return "";
    }
    return "";
}


# EN: Establish the supervisor incarnation and bind an exact resident.
# RU: Проверить поколение супервизора и закрепить точного резидента.
disattach(endpoint: ref Endpoint, commands, results: ref Sys->FD, pid: int): int
{
    if (commands == nil || results == nil || pid < 0) {
        return 0;
    }
    hello := disrpc(endpoint, commands, results, "hello 0");
    session := disfield(hello, "session");
    slot := disfield(hello, "reload_slot");
    endpoint.reloadslot = -1;
    if (slot == "0" || slot == "1") {
        endpoint.reloadslot = int slot;
    }
    if (len session != 32) {
        return 0;
    }
    for (at := 0; at < len session; ++at) {
        ch := session[at];
        if ((ch < '0' || ch > '9') && (ch < 'a' || ch > 'f')) {
            return 0;
        }
    }
    endpoint.token = session;
    endpoint.displaynative = disfield(hello, "display") == "true";
    endpoint.disevents = disfield(hello, "events") == "true";
    if (pid == 0) {
        pid = int disfield(disrpc(endpoint, commands, results, "list 0"), "pid");
    }
    endpoint.pid = pid;
    return pid > 0 && disfield(disrpc(endpoint, commands, results, "status " + string pid), "ok") == "true";
}


# EN: Render the checked location and bounded frames from the frozen owner.
# RU: Показать проверенную позицию и ограниченные кадры остановленного владельца.
disinspect(endpoint: ref Endpoint, commands, results: ref Sys->FD, view: ref Reply, poll: int)
{
    endpoint.stop = nil;
    pid := string endpoint.pid;
    status := disrpc(endpoint, commands, results, "status " + pid);
    if (disfield(status, "ok") != "true") {
        disdisplayclock(endpoint, DisplayPaused);
        view.status = Refused;
        view.attached = 0;
        view.capabilities = 0;
        view.source = "DisVM target is unavailable.";
        return;
    }
    for (saved := endpoint.dispoints; saved != nil; saved = tl saved) {
        (modulepath, pc) := hd saved;
        if (modulepath != "") {
            view.points += "D " + string pc + " " + modulepath + "\n";
        }
    }
    for (labels := endpoint.dislabels; labels != nil; labels = tl labels) {
        (nil, nil, path, line) := hd labels;
        view.points += "L " + string line + " " + symbolhex(path) + "\n";
    }
    endpoint.offset = disfield(status, "pc");
    state := disfield(status, "state");
    view.source = "DisVM PID " + pid + " " + state + "\n" +
        disfield(status, "path") + "\n" + disfield(status, "module") + " @" + endpoint.offset;
    retained := disfield(status, "retained") == "true";
    if (retained) {
        endpoint.stop = disfield(status, "steps");
    }
    display := disdisplayfollow(endpoint, state, disfield(status, "requested") == "true", retained);
    if (display != "") {
        view.source += "\n" + display;
    }
    observed := state + "/" + endpoint.stop + "/" + display;
    if (poll && endpoint.observed == observed) {
        view.changed = 0;
        return;
    }
    endpoint.observed = observed;
    if (!retained) {
        return;
    }
    graph := disrpc(endpoint, commands, results, "watch " + pid + " 0");
    steps := disfield(graph, "steps");
    if (disfield(graph, "ok") == "true" && (steps == "" || steps == endpoint.stop)) {
        view.watch = ref Watch(disfield(graph, "graph"), disfield(graph, "partial") == "true", nil, steps, nil);
    } else {
        endpoint.observed = nil; # A busy graph is retried while the frame remains frozen.
    }
    for (frame := 0; frame < 8; ++frame) {
        suffix := pid + " " + string frame;
        row := disrpc(endpoint, commands, results, "backtrace " + suffix);
        if (disfield(row, "ok") != "true") {
            break;
        }
        if (frame == 0) {
            endpoint.disframe = row;
        }
        disrememberframe(endpoint, row);
        if (frame == 0 && view.watch != nil && steps != "" && disfield(row, "steps") == steps) {
            view.watch.symbols = dissymbols(row);
        }
        view.stack += "#" + string frame + " PC=" + disfield(row, "pc") +
            " frame bytes=" + disfield(row, "bytes") + "\n";
        row = disrpc(endpoint, commands, results, "locals " + suffix);
        if (disfield(row, "ok") == "true") {
            view.data += "#" + string frame + " " + disfield(row, "locals") + "\n";
        }
    }
}


# EN: Submit an exact supervisor command using the selected PID.
# RU: Передать команду супервизору с уже выбранным PID.
discontrol(endpoint: ref Endpoint, commands, results: ref Sys->FD, operation: int, point: string): int
{
    pid := string endpoint.pid;
    command: string;
    modulepath := disfield(endpoint.disframe, "pathhex");
    explicit := 0;
    case operation {
    Pause =>
        command = "pause " + pid;
    Continue =>
        command = "continue " + pid;
    Step =>
        command = "step " + pid;
    Next =>
        command = "next " + pid;
    Finish =>
        command = "finish " + pid;
    Break or Clear =>
        if (point == "") {
            point = endpoint.offset;
        }
        if (len point > 5 && point[:5] == "line ") {
            (modulepath, point) = dissourcepoint(endpoint, point[5:]);
            if (point == nil) {
                return Refused;
            }
            explicit = 1;
        }
        if (len point > 3 && point[:3] == "pc ") {
            (fields, words) := sys->tokenize(point[3:], " ");
            if (fields != 2) {
                return Invalid;
            }
            point = hd words;
            modulepath = hd tl words;
            explicit = 1;
        }
        if (!decimal(point) || len point > 10) {
            return Invalid;
        }
        if (!explicit && (endpoint.stop == nil || modulepath == "")) {
            return Refused;
        }
        command = "break " + pid + " " + point;
        if (operation == Clear) {
            command = "clear " + pid + " " + point;
        }
        if (explicit) {
            command += " " + modulepath;
        }
    * =>
        return Unsupported;
    }
    if ((operation == Step || operation == Next) && point != "instruction") {
        command += disstepinterval(endpoint);
    }
    if (operation == Pause || (endpoint.stop != nil && (operation == Step || operation == Next || operation == Finish))) {
        disdisplayclock(endpoint, DisplayPaused);
    }
    if (disfield(disrpc(endpoint, commands, results, command), "ok") != "true") {
        return Refused;
    }
    if (operation == Step || operation == Next || operation == Finish || operation == Continue) {
        endpoint.displaystep = operation != Continue;
    }
    if (operation == Break || operation == Clear) {
        stored := endpoint.dispoints;
        endpoint.dispoints = nil;
        for (; stored != nil; stored = tl stored) {
            (path, pc) := hd stored;
            if (pc != int point || path != modulepath) {
                endpoint.dispoints = (path, pc) :: endpoint.dispoints;
            }
        }
        if (operation == Break) {
            endpoint.dispoints = (modulepath, int point) :: endpoint.dispoints;
        }
        dismarkpoint(endpoint, modulepath, int point, operation == Break);
    }
    return Ok;
}
