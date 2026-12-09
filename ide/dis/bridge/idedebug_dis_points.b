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
    (sidecar, data) := dissidecar(anchor);
    return (data, name, sidecar, int count);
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
        (data, name, nil, count) := dispointdata(endpoint, disfield(frame, "pathhex"));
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
    for (images := endpoint.disimages; images != nil; images = tl images) {
        image := hd images;
        matches := 0;
        for (files := image.files; files != nil; files = tl files) {
            if (hd files == path) {
                matches = 1;
                break;
            }
        }
        if (!matches) {
            continue;
        }
        data := disimagebytes(endpoint, image);
        if (data != nil) {
            pc := reloaddispc(scripts, data, image.name, image.anchor, path, image.instructions, line, disdraft(endpoint));
            if (pc >= 0) {
                if (found != nil) {
                    return (nil, nil);
                }
                modulepath = image.path;
                found = string pc;
            }
        }
    }
    for (known := endpoint.disframes; known != nil; known = tl known) {
        frame := hd known;
        image := disimage(endpoint.disimages, disfield(frame, "pathhex"));
        if (image != nil && image.files != nil) {
            continue;
        }
        (map, name, anchor, count) := dispointmap(frame);
        if (map != nil) {
            pc := reloaddispc(scripts, map, name, anchor, path, count, line, disdraft(endpoint));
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


# EN: Read a matching map by exact module identity, including loaded or declared images.
# RU: Прочитать карту по точному модулю, в том числе загруженному либо объявленному заранее.
dispointdata(endpoint: ref Endpoint, path: string): (array of byte, string, string, int)
{
    image := disimage(endpoint.disimages, path);
    if (image != nil) {
        data := disimagebytes(endpoint, image);
        if (data != nil) {
            return (data, image.name, image.anchor, image.instructions);
        }
    }
    for (known := endpoint.disframes; known != nil; known = tl known) {
        if (disfield(hd known, "pathhex") == path) {
            return dispointmap(hd known);
        }
    }
    return (nil, nil, nil, 0);
}


# EN: Resolve an exact logical PC back to its canonical authored line.
# RU: Разрешить точный логический PC в канонический исходник и строку.
dispointlocation(scripts: Limboscript, data: array of byte, name, anchor: string, pc, count, draft: int): (string, int)
{
    if (data == nil || scripts == nil || pc < 0 || pc >= count) {
        return (nil, 0);
    }
    (fields, words) := sys->tokenize(scripts->symbols(data, name, pc, count), " ");
    if (fields != 5 || !decimal(hd words)) {
        return (nil, 0);
    }
    return (dissymbolsource(symbolunhex(hd tl tl words), anchor, draft), int hd words);
}


# EN: Resolve a source or PC request, compile any condition, and record only acknowledged points.
# RU: Разрешить исходник или PC, скомпилировать условие и запомнить только подтверждённые точки.
dissetpoint(endpoint: ref Endpoint, commands, results: ref Sys->FD, operation: int, point: string): (int, string)
{
    expression: string;
    verb := "break";
    if (operation == Clear) {
        verb = "clear";
    }
    linepoint := len point > 3 && point[:3] == "if ";
    pcpoint := len point > 6 && point[:6] == "if-pc ";
    if (linepoint || pcpoint) {
        if (operation != Break || !endpoint.disconditions) {
            return (Unsupported, "This DisVM supervisor does not accept compiled conditions.");
        }
        divide := 0;
        while (divide < len point && point[divide] != '\t') {
            divide++;
        }
        if (divide + 1 >= len point) {
            return (Invalid, "Enter a condition for this breakpoint.");
        }
        expression = point[divide+1:];
        if (len array of byte expression > 256) {
            return (Invalid, "A Dis breakpoint condition can contain up to 256 UTF-8 bytes.");
        }
        if (linepoint) {
            point = "line " + point[3:divide];
        } else {
            point = "pc " + point[6:divide];
        }
        verb = "break-if";
    }
    modulepath, pc: string;
    if (len point > 5 && point[:5] == "line ") {
        (modulepath, pc) = dissourcepoint(endpoint, point[5:]);
        if (pc == nil) {
            return (Refused, "This line has no unique executable Dis instruction in the available maps.");
        }
    } else if (len point > 3 && point[:3] == "pc ") {
        (fields, words) := sys->tokenize(point[3:], " ");
        if (fields != 2) {
            return (Invalid, nil);
        }
        pc = hd words;
        modulepath = hd tl words;
    } else {
        if (endpoint.stop == nil) {
            return (Refused, nil);
        }
        modulepath = disfield(endpoint.disframe, "pathhex");
        pc = point;
        if (pc == nil) {
            pc = disfield(endpoint.disframe, "sourcepc");
        }
    }
    if (!decimal(pc) || len pc > 10 || int pc > 2147483647 || symbolunhex(modulepath) == nil) {
        return (Invalid, nil);
    }
    command := verb + " " + string endpoint.pid + " " + pc + " " + modulepath;
    source: string;
    line := 0;
    if (operation == Break) {
        (map, name, anchor, count) := dispointdata(endpoint, modulepath);
        scripts := load Limboscript Limboscript->PATH;
        (source, line) = dispointlocation(scripts, map, name, anchor, int pc, count, disdraft(endpoint));
        if (expression != nil) {
            if (scripts == nil || map == nil) {
                return (Refused, "Load the matching Limbo symbol map to bind this condition's locals.");
            }
            slots := scripts->slots(map, name, int pc, count);
            (plan, problem) := discondition(expression, slots);
            if (plan == nil) {
                return (Refused, problem);
            }
            command += " " + string count + " " + plan;
        }
    }
    if (disfield(disrpc(endpoint, commands, results, command), "ok") != "true") {
        return (Refused, nil);
    }
    kept: list of ref DisPoint;
    for (prior := endpoint.disresident.points; prior != nil; prior = tl prior) {
        saved := hd prior;
        if (saved.modulepath != modulepath || saved.pc != int pc) {
            kept = saved :: kept;
        }
    }
    if (operation == Break) {
        kept = ref DisPoint(modulepath, int pc, source, line, expression) :: kept;
    }
    endpoint.disresident.points = kept;
    return (Ok, nil);
}
