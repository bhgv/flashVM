# Copyright (c) 2026 bhgv
# EN: Resolve Limbo source gutter commands against confirmed Dis modules and maps.
# RU: Разрешать команды поля исходника Limbo по подтверждённым модулям Dis и картам.


# EN: Keep the newest coordinate for a bounded set of visited modules in this image.
# RU: Хранить свежие координаты ограниченного набора посещённых модулей образа.
disrememberframe(endpoint: ref Endpoint, frame: string)
{
    path := disfield(frame, "pathhex");
    if (path == "") {
        return;
    }
    older: list of string;
    for (rest := endpoint.disframes; rest != nil && len older < 15; rest = tl rest) {
        if (disfield(hd rest, "pathhex") != path) {
            older = hd rest :: older;
        }
    }
    keep: list of string;
    for (; older != nil; older = tl older) {
        keep = hd older :: keep;
    }
    # Keep admission independent of the order in which the debugger unwinds frames.
    # Порядок обхода кадров не влияет на разрешение неоднозначных исходников.
    endpoint.disframes = frame :: keep;
}


# EN: Read a matching module's sidecar beside its executable or in the IDE workspace.
# RU: Прочитать карту модуля рядом с образом либо в рабочей области IDE.
dispointmap(frame: string): (array of byte, string, string, int)
{
    anchor := symbolunhex(disfield(frame, "pathhex"));
    name := symbolunhex(disfield(frame, "namehex"));
    count := disfield(frame, "instructions");
    if (len anchor < 5 || anchor[len anchor-4:] != ".dis" || name == "" ||
        !decimal(count) || len count > 10 || int count <= 0 || (int disfield(frame, "flags") & 6) != 0) {
        return (nil, nil, nil, 0);
    }
    anchor = anchor[:len anchor-4] + ".sbl";
    data := symbolread(anchor);
    if (data == nil) {
        anchor = "/" + anchor[symbolbase(anchor):];
        data = symbolread(anchor);
    }
    return (data, name, anchor, int count);
}


# EN: Convert copied source coordinates to a forward, stop-scoped Dis instruction interval.
# RU: Преобразовать копию координат исходника в прямой интервал Dis для этой остановки.
disstepinterval(endpoint: ref Endpoint): string
{
    frame := endpoint.disframe;
    pc := disfield(frame, "sourcepc");
    if (endpoint.stop == nil || disfield(frame, "steps") != endpoint.stop || !decimal(pc)) {
        return nil;
    }
    span := disfield(frame, "span");
    if (span == "") {
        (data, name, nil, count) := dispointmap(frame);
        scripts := load Limboscript Limboscript->PATH;
        if (data == nil || scripts == nil) {
            return nil;
        }
        span = scripts->span(data, name, int pc, count);
    }
    (count, bounds) := sys->tokenize(span, " ");
    if (count != 2 || !decimal(hd bounds) || !decimal(hd tl bounds) ||
        int pc < int hd bounds || int pc >= int hd tl bounds) {
        return nil;
    }
    return " " + pc + " " + hd tl bounds + " " + endpoint.stop;
}


# EN: Return one exact module and PC for the requested IDE line and canonical source path.
# RU: Вернуть точный модуль и PC для строки и канонического пути исходника IDE.
dissourcepoint(endpoint: ref Endpoint, location: string): (string, string)
{
    at := 0;
    for (; at < len location && location[at] >= '0' && location[at] <= '9'; ++at) {
    }
    if (!at || at > 10 || at + 1 >= len location || location[at] != ' ' || int location[:at] <= 0) {
        return (nil, nil);
    }
    line := int location[:at];
    path := location[at+1:];
    if (path[0] != '/' || len array of byte path > 256) {
        return (nil, nil);
    }
    scripts := load Limboscript Limboscript->PATH;
    if (scripts == nil) {
        return (nil, nil);
    }
    modulepath, found: string;
    for (known := endpoint.disframes; known != nil; known = tl known) {
        frame := hd known;
        (map, name, anchor, count) := dispointmap(frame);
        if (map != nil) {
            pc := reloaddispc(scripts, map, name, anchor, path, count, line);
            if (pc >= 0) {
                if (found != nil) {
                    return (nil, nil);
                }
                modulepath = disfield(frame, "pathhex");
                found = string pc;
            }
        }
    }
    return (modulepath, found);
}


# EN: Confirm or remove a source marker only after the native PC command succeeds.
# RU: Подтвердить либо снять метку строки после успеха нативной команды для PC.
dismarkpoint(endpoint: ref Endpoint, path: string, pc, enabled: int)
{
    keep: list of (string, int, string, int);
    for (labels := endpoint.disresident.labels; labels != nil; labels = tl labels) {
        (modulepath, previous, nil, nil) := hd labels;
        if (modulepath != path || previous != pc) {
            keep = hd labels :: keep;
        }
    }
    endpoint.disresident.labels = keep;
    if (!enabled) {
        return;
    }
    scripts := load Limboscript Limboscript->PATH;
    if (scripts == nil) {
        return;
    }
    for (known := endpoint.disframes; known != nil; known = tl known) {
        frame := hd known;
        if (disfield(frame, "pathhex") == path) {
            (map, name, anchor, count) := dispointmap(frame);
            if (map != nil && pc < count) {
                (fields, words) := sys->tokenize(scripts->symbols(map, name, pc, count), " ");
                if (fields == 5 && decimal(hd words)) {
                    source := symbolsource(symbolunhex(hd tl tl words), anchor);
                    if (source != nil) {
                        endpoint.disresident.labels = (path, pc, source, int hd words) :: keep;
                    }
                }
            }
            return;
        }
    }
}
