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
    endpoint.distasks = disfield(hello, "tasks") == "true";
    if (pid == 0) {
        pid = int disfield(disrpc(endpoint, commands, results, "list 0"), "pid");
    }
    if (pid <= 0 || disfield(disrpc(endpoint, commands, results, "status " + string pid), "ok") != "true") {
        endpoint.token = nil;
        return 0;
    }
    endpoint.disgeneration++;
    endpoint.disclockpid = pid;
    disswitch(endpoint, pid);
    return 1;
}


# EN: Render the checked location and bounded frames from the frozen owner.
# RU: Показать проверенную позицию и ограниченные кадры остановленного владельца.
disinspect(endpoint: ref Endpoint, commands, results: ref Sys->FD, view: ref Reply, poll: int)
{
    endpoint.stop = nil;
    pid := string endpoint.pid;
    status := disrpc(endpoint, commands, results, "status " + pid);
    busy := 0;
    if (endpoint.distasks) {
        busy = disregistry(endpoint, commands, results, view);
    }
    if (disfield(status, "ok") != "true") {
        view.capabilities = 0;
        if (endpoint.distasks && busy >= 0 && endpoint.disclockpid > 0 && disfield(status, "error") == "gone") {
            display := disdisplayfollow(endpoint, busy != 0);
            view.source = "DisVM PID " + pid + " finished.\n" + display;
            observed := "gone/" + display + "/" + string view.taskflags;
            view.changed = !poll || endpoint.observed != observed || endpoint.tasks != view.tasks;
            endpoint.observed = observed;
            endpoint.tasks = view.tasks;
        } else {
            disdisplayclock(endpoint, DisplayPaused);
            view.status = Refused;
            view.attached = 0;
            view.source = "DisVM target is unavailable.";
        }
        return;
    }
    for (saved := endpoint.disresident.points; saved != nil; saved = tl saved) {
        (modulepath, pc) := hd saved;
        if (modulepath != "") {
            view.points += "D " + string pc + " " + modulepath + "\n";
        }
    }
    for (labels := endpoint.disresident.labels; labels != nil; labels = tl labels) {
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
        endpoint.displaystep = 0;
    }
    held := busy != 0 || disfield(status, "requested") == "true" || retained || endpoint.displaystep;
    display := disdisplayfollow(endpoint, held);
    if (display != "") {
        view.source += "\n" + display;
    }
    observed := state + "/" + endpoint.stop + "/" + display + "/" + string view.taskflags;
    if (poll && endpoint.observed == observed && endpoint.tasks == view.tasks) {
        view.changed = 0;
        return;
    }
    endpoint.observed = observed;
    endpoint.tasks = view.tasks;
    if (!retained) {
        return;
    }
    disstack(endpoint, commands, results, view);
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
    SelectTask =>
        return disselect(endpoint, commands, results, point);
    SelectFrame =>
        return disselectframe(endpoint, commands, results, point);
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
        endpoint.displaystep = !endpoint.distasks && operation != Continue;
    }
    if (operation == Break || operation == Clear) {
        stored := endpoint.disresident.points;
        endpoint.disresident.points = nil;
        for (; stored != nil; stored = tl stored) {
            (path, pc) := hd stored;
            if (pc != int point || path != modulepath) {
                endpoint.disresident.points = (path, pc) :: endpoint.disresident.points;
            }
        }
        if (operation == Break) {
            endpoint.disresident.points = (modulepath, int point) :: endpoint.disresident.points;
        }
        dismarkpoint(endpoint, modulepath, int point, operation == Break);
    }
    return Ok;
}
