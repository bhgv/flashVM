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
    pick route := endpoint.target {
    Dis =>
        if (route.localkey != "") {
            runner := load Limboscript Limboscript->PATH;
            if (runner == nil) {
                return nil;
            }
            response := runner->debugcmd(route.localkey, command);
            if (len response > 0 && response[len response - 1] == '\n') {
                return response[:len response - 1];
            }
            return nil;
        }
    }
    if (commands == nil || results == nil) {
        return nil;
    }
    bytes := array of byte (command + "\n");
    if (sys->write(commands, bytes, len bytes) != len bytes) {
        return nil;
    }
    data := array[4096] of byte;
    for (used := 0; used < len data;) {
        count := sys->read(results, data[used:], len data - used);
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
    width := len prefix;
    limit := len text;
    for (at := 1; at + width <= limit; ++at) {
        if ((at != 1 && text[at-1] != ',') || text[at:at+width] != prefix) {
            continue;
        }
        start := at + width;
        if (start == limit) {
            return "";
        }
        if (text[start] == '"') {
            for (end := start+1; end < limit; ++end) {
                if (text[end] == '"') {
                    return text[start+1:end];
                }
                if (text[end] == '\\') {
                    ++end;
                }
            }
        } else {
            for (end := start; end < limit; ++end) {
                if (text[end] == ',' || text[end] == '}') {
                    return text[start:end];
                }
            }
        }
        return "";
    }
    return "";
}


# EN: Read the retained local entry, waiting only for its own revision changes.
# A one-second command deadline is not a periodic status timer.
# RU: Прочитать остановленный локальный вход, ожидая изменения его ревизии.
# Срок команды одна секунда, а не таймер опроса.
localentry(endpoint: ref Endpoint, key, status: string): string
{
    runner := load Limboscript Limboscript->PATH;
    if (runner == nil) {
        return nil;
    }
    cursor := runner->debugrecv(key, big 0, 0);
    started := sys->millisec();
    while (cursor > big 0) {
        verified := disrpc(endpoint, nil, nil, status);
        if (disfield(verified, "retained") == "true") {
            return verified;
        }
        remaining := 1000 - (sys->millisec() - started);
        if (remaining <= 0) {
            break;
        }
        cursor = runner->debugrecv(key, cursor, remaining);
    }
    return nil;
}


# EN: Establish the supervisor incarnation and bind an exact resident.
# RU: Проверить поколение супервизора и закрепить точного резидента.
disattach(endpoint: ref Endpoint, commands, results: ref Sys->FD, pid: int): int
{
    if (pid < 0) {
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
    endpoint.disconditions = disfield(hello, "conditions") == "true";
    if (pid == 0) {
        pid = int disfield(disrpc(endpoint, commands, results, "list 0"), "pid");
    }
    verified := "";
    if (pid > 0) {
        status := "status " + string pid;
        pick route := endpoint.target {
        Dis =>
            if (route.localkey != "") {
                verified = localentry(endpoint, route.localkey, status);
            } else {
                verified = disrpc(endpoint, commands, results, status);
            }
        }
    }
    if (disfield(verified, "ok") != "true") {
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
        if (endpoint.distasks && busy >= 0 && disfield(status, "error") == "gone") {
            display := disdisplayfollow(endpoint, endpoint.disclockpid == 0 || busy != 0);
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
        point := hd saved;
        suffix := "";
        if (point.condition != nil) {
            suffix = " " + symbolhex(point.condition);
        }
        view.points += "D " + string point.pc + " " + point.modulepath + suffix + "\n";
        if (point.source != nil && point.line > 0) {
            view.points += "L " + string point.line + " " + symbolhex(point.source) + suffix + "\n";
        }
    }
    endpoint.offset = disfield(status, "pc");
    state := disfield(status, "state");
    view.source = "DisVM PID " + pid + " " + state + "\n" +
        disfield(status, "path") + "\n" + disfield(status, "module") + " @" + endpoint.offset;
    if (disfield(status, "guard_error") == "true") {
        view.source += "\nBreakpoint stopped because a condition operand is unavailable at this instruction.";
    }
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
    catalog := discatalog(endpoint, commands, results, disfield(status, "catalog"));
    if (catalog != nil) {
        view.catalog = catalog;
    }
    observed := state + "/" + endpoint.stop + "/" + display + "/" + string view.taskflags;
    if (poll && endpoint.observed == observed && endpoint.tasks == view.tasks && view.catalog == nil) {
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
    return Ok;
}
