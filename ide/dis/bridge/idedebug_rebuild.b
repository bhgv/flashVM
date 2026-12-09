# Copyright (c) 2026 bhgv
# EN: Build applied workspace sources before replacing the selected VM image.
# RU: Собрать применённые исходники перед заменой выбранного образа VM.

# EN: Split source without dropping blank lines, so old breakpoints keep their coordinates.
# RU: Разделить исходник с сохранением пустых строк для координат точек останова.
sourcelines(text: string): array of string
{
    lines: list of string;
    count := 0;
    for (start := 0; start <= len text;) {
        end := start;
        for (; end < len text && text[end] != '\n'; ++end) {
        }
        lines = text[start:end] :: lines;
        ++count;
        start = end + 1;
    }
    result := array[count] of string;
    for (; lines != nil; lines = tl lines) {
        result[--count] = hd lines;
    }
    return result;
}

# EN: Match unchanged prefix/suffix and unique surviving lines inside the edit.
# RU: Сопоставить неизменные края и единственные совпадающие строки внутри правки.
reloadline(edits: list of ref Edit, files: Idefileops, path: string, line: int): int
{
    for (; edits != nil && (hd edits).path != path; edits = tl edits) {
    }
    if (edits == nil || line <= 0) {
        return line;
    }
    (status, text) := files->read(sys, path, Fircompiler->MaxWorkspaceSource);
    if (status != Idefileops->Ok) {
        return 0;
    }
    return reloadtextline((hd edits).before, text, line);
}


# EN: Relocate a positive line between the exact old and replacement snapshots.
# RU: Перенести положительную строку между точными снимками старого и нового исходника.
reloadtextline(old, text: string, line: int): int
{
    before := sourcelines(old);
    after := sourcelines(text);
    if (line > len before) {
        return 0;
    }
    first := 0;
    oldend := len before;
    newend := len after;
    for (; first < oldend && first < newend && before[first] == after[first]; ++first) {
    }
    for (; first < oldend && first < newend && before[oldend-1] == after[newend-1]; --oldend) {
        --newend;
    }
    if (line > oldend) {
        line += len after - len before;
    } else if (line > first) {
        found := 0;
        for (at := first; at < newend; ++at) {
            if (before[line-1] == after[at]) {
                if (found) {
                    found = 0;
                    break;
                }
                found = at+1;
            }
        }
        if (found) {
            line = found;
        } else if (line > newend) {
            line = newend;
        }
    }
    if (line < 1) {
        return 1;
    }
    if (line > len after) {
        return len after;
    }
    return line;
}

# EN: Encode a counted binary linker field or playback fragment.
# RU: Закодировать двоичное поле линкера или фрагмент загрузки.
reloadhex(data: array of byte): string
{
    digits := "0123456789abcdef";
    result := "";
    for (i := 0; i < len data; ++i) {
        value := int data[i];
        result[len result] = digits[value >> 4];
        result[len result] = digits[value & 15];
    }
    return result;
}

# EN: Build a single AS2 entry using the existing one-frame build recipe.
# RU: Собрать один файл AS2 по существующему однокадровому рецепту.
singleflash(tools: Fircompiler, path: string, data: array of byte): (array of byte, string)
{
    (status, actions, nil, diagnostic, nil, line, nil, nil, nil, nil) :=
        tools->compile(Fircompiler->AS2, Fircompiler->DebugActions, 0, data, "1");
    if (status != Fircompiler->Ok) {
        return (nil, sys->sprint("%s:%d %s", path, line, diagnostic));
    }
    label := symbolhex(path);
    plan := "1 " + reloadhex(data) + " " + label + "\n\nSWLP1 24 1 A " + reloadhex(actions) + " F E";
    return tools->scene(array of byte plan, Fircompiler->SceneDebug);
}

# EN: Upload the checked pair to the retained timeline and restore its source points.
# RU: Загрузить проверенную пару в удержанную шкалу и вернуть точки исходников.
reloadflash(endpoint: ref Endpoint, route: ref Target.Flash, request: Request,
    result: ref Reply, files: Idefileops, bundle: array of byte): string
{
    state := flashrows(route.state);
    generation := flashfield(state, "debug.reload=");
    if (!decimal(generation) || endpoint.taskid != "0" || endpoint.pointpartial) {
        return "Select the Flash timeline with a complete breakpoint snapshot and reload support.";
    }
    if (len bundle >= 4 && string bundle[:4] == "FVP1" && flashfield(state, "debug.project=") != "FVP1") {
        return "The connected FlashVM player does not support rebuilding loaded movies.";
    }
    points: list of (string, int, string);
    (nil, rows) := sys->tokenize(endpoint.points, "\n");
    for (; rows != nil; rows = tl rows) {
        (count, fields) := sys->tokenize(hd rows, " ");
        if ((count != 3 && count != 4) || !decimal(hd fields)) {
            return "A Flash breakpoint has no source coordinate in the selected build entry.";
        }
        label := symbolunhex(hd tl tl fields);
        name := flashsourcepath(label);
        workspace := symbolsource(name, "/");
        line := reloadline(request.edits, files, workspace, int hd fields);
        if (workspace != nil) {
            label = workspace;
        }
        if (!line) {
            return "Could not read the edited source for breakpoint relocation.";
        }
        expression := "";
        if (count == 4) {
            expression = hd tl tl tl fields;
        }
        points = (symbolhex(label), line, expression) :: points;
    }
    command := endpoint.stop;
    if (!flashcommand(route.state, "reload-begin " + command + " " + string len bundle)) {
        return "Target refused to stage the Flash image. The original stop is retained.";
    }
    for (at := 0; at < len bundle;) {
        end := at + 768;
        if (end > len bundle) {
            end = len bundle;
        }
        if (!flashcommand(route.state, "reload-bytes " + command + " " + string at + " " + reloadhex(bundle[at:end]))) {
            return "Flash image upload was interrupted. The original stop is retained.";
        }
        at = end;
    }
    if (!flashcommand(route.state, "reload-commit " + command)) {
        return "Target rejected the Flash image or its symbols. The original stop is retained.";
    }
    if (flashfield(flashrows(route.state), "debug.reload=") == generation) {
        return "FlashVM did not admit the replacement movie.";
    }
    result.reloaded = 1;
    if (!flashcommand(route.state, "debug")) {
        return "The rebuilt Flash movie is ready. Could not attach its debugger.";
    }
    warning := "";
    for (; points != nil; points = tl points) {
        (label, moved, expression) := hd points;
        command = "break-line " + string moved + " " + label;
        if (expression != "") {
            command = "break-line-if " + string moved + " " + label + " " + expression;
        }
        if (!flashcommand(route.state, command)) {
            warning += "\nNo executable Flash action for breakpoint at " + symbolunhex(label) + ":" + string moved + ".";
        }
    }
    if (request.operation != Continue && request.operation != ContinueAll && !flashcommand(route.state, "arm-step")) {
        return "The rebuilt Flash movie is ready. Could not arm its entry stop." + warning;
    }
    if (!flashcommand(route.state, "start")) {
        return "The rebuilt Flash movie is ready. Could not start it." + warning;
    }
    result.diagnostic = warning;
    return nil;
}

# EN: Find an original Dis instruction by source location in the compiled entry.
# RU: Найти оригинальную Dis-инструкцию по координате в собранном модуле.
reloaddispc(scripts: Limboscript, data: array of byte, name, anchor, path: string, count, line, draft: int): int
{
    (nil, rows) := sys->tokenize(scripts->symbols(data, name, -line, count), "\n");
    for (; rows != nil; rows = tl rows) {
        (n, fields) := sys->tokenize(hd rows, " ");
        if (n == 2 && dissymbolsource(symbolunhex(hd fields), anchor, draft) == path) {
            return int hd tl fields;
        }
    }
    return -1;
}

# EN: Match the new bytes against the fixed inactive file on the target host.
# RU: Сопоставить новый образ с неактивным файлом на хосте цели.
reloadfingerprint(image: array of byte): string
{
    hash := big 2166136261;
    for (i := 0; i < len image; ++i) {
        hash = ((hash ^ big image[i]) * big 16777619) & big 4294967295;
    }
    return string hash;
}

# EN: Format exact coordinates for reinstalling an ordinary or authored conditional breakpoint.
# RU: Сформировать точные координаты для восстановления обычной или условной точки.
reloaddispoint(path: string, pc: int, expression: string): string
{
    coordinate := string pc + " " + path;
    if (expression != nil) {
        return "if-pc " + coordinate + "\t" + expression;
    }
    return "pc " + coordinate;
}


# EN: Send the two buffers through the private debugger descriptors in bounded, ordered chunks.
# RU: Передать оба буфера по приватным дескрипторам отладчика ограниченными частями по порядку.
uploaddis(endpoint: ref Endpoint, route: ref Target.Dis, image, symbols: array of byte): string
{
    reply := disrpc(endpoint, route.commands, route.results, "reload-begin " + string len image + " " + string len symbols);
    if (disfield(reply, "ok") != "true") {
        return "The attached DisVM did not accept an in-memory rebuild.";
    }
    products := array[] of {image, symbols};
    for (part := 0; part < len products; ++part) {
        data := products[part];
        for (start := 0; start < len data;) {
            end := start + 512;
            if (end > len data) {
                end = len data;
            }
            reply = disrpc(endpoint, route.commands, route.results,
                "reload-bytes " + string part + " " + string start + " " + reloadhex(data[start:end]));
            if (disfield(reply, "ok") != "true") {
                disrpc(endpoint, route.commands, route.results, "reload-abort");
                return "The attached DisVM rejected a rebuild fragment.";
            }
            start = end;
        }
    }
    return nil;
}


# EN: Compile in the workspace, replace the root from memory, and restore points.
# RU: Собрать в рабочей области, заменить корень из памяти и восстановить точки.
reloaddis(endpoint: ref Endpoint, route: ref Target.Dis, request: Request, result: ref Reply,
    tools: Fircompiler, files: Idefileops, path: string, data: array of byte): string
{
    if (endpoint.reloadslot < 0) {
        return "The attached DisVM was started without an authorized replacement image.";
    }
    (status, image, symbols, diagnostic, nil, line, nil, nil, location, nil) :=
        tools->compile(Fircompiler->Limbo, Fircompiler->Dis, 0, data, path);
    if (status != Fircompiler->Ok || image == nil || symbols == nil) {
        if (location != nil) {
            path = location;
        }
        return sys->sprint("%s:%d %s", path, line, diagnostic);
    }
    scripts := load Limboscript Limboscript->PATH;
    points: list of (string, int, string);
    deferred: list of ref DisPoint;
    root := endpoint.disrootimage;
    if (root == nil) {
        root = disfield(endpoint.disframe, "pathhex");
    }
    (oldsymbols, oldname, anchor, oldcount) := dispointdata(endpoint, root);
    for (saved := endpoint.disresident.points; saved != nil; saved = tl saved) {
        point := hd saved;
        if (point.modulepath != root) {
            deferred = point :: deferred;
            continue;
        }
        source := point.source;
        line := point.line;
        if (source == nil) {
            (source, line) = dispointlocation(scripts, oldsymbols, oldname, anchor, point.pc, oldcount, 0);
        }
        if (source == nil || !line) {
            return "A Dis breakpoint has no source coordinate in the original root module.";
        }
        moved := reloadline(request.edits, files, source, line);
        if (!moved) {
            return "Could not read the edited source for breakpoint relocation.";
        }
        points = (source, moved, point.condition) :: points;
    }
    failure := uploaddis(endpoint, route, image, symbols);
    if (failure != nil) {
        return failure;
    }
    previous := endpoint.pid;
    answer := disrpc(endpoint, route.commands, route.results,
        "reload-memory " + string previous + " " + endpoint.stop + " " + reloadfingerprint(image));
    if (disfield(answer, "reloaded") != "true") {
        disrpc(endpoint, route.commands, route.results, "reload-abort");
        return "Target rejected the Dis reload at this stop or could not start the replacement.";
    }
    result.reloaded = 1;
    pages := endpoint.dispages;
    endpoint.dispages = nil;
    endpoint.disframes = nil;
    endpoint.disimages = nil;
    endpoint.discatalogrev = nil;
    endpoint.disrootimage = nil;
    endpoint.disresidents = nil;
    endpoint.disresident = nil;
    endpoint.stop = nil;
    endpoint.tasks = nil;
    endpoint.observed = nil;
    endpoint.token = nil;
    replacement := int disfield(answer, "pid");
    for (i := 0; i < 100; ++i) {
        if (endpoint.token == nil && disattach(endpoint, route.commands, route.results, replacement)) {
            # EN: Use the root confirmed through the same retained supervisor.
            # RU: Использовать корень, подтверждённый прежним супервизором.
            endpoint.dispages = moveddispages(pages, previous, endpoint.pid);
        }
        if (endpoint.disresident != nil) {
            inspect(endpoint, result, 0);
            if (endpoint.stop != nil) {
                result.status = Ok;
                break;
            }
        }
        sys->sleep(20);
    }
    if (endpoint.stop == nil) {
        return "DisVM restarted but its entry stop was not reached.";
    }
    name := symbolunhex(disfield(endpoint.disframe, "namehex"));
    count := int disfield(endpoint.disframe, "instructions");
    modulepath := disfield(endpoint.disframe, "pathhex");
    if (endpoint.disrootimage != nil) {
        modulepath = endpoint.disrootimage;
        image := disimage(endpoint.disimages, modulepath);
        if (image != nil) {
            name = image.name;
            count = image.instructions;
        }
    }
    warning := "";
    for (; points != nil; points = tl points) {
        (source, moved, expression) := hd points;
        pc := reloaddispc(scripts, symbols, name, path, source, count, moved, 0);
        if (pc < 0) {
            warning += "\nNo executable Dis instruction for breakpoint at " + source + ":" + string moved + ".";
        } else {
            (pointstatus, reason) := dissetpoint(endpoint, route.commands, route.results, Break,
                reloaddispoint(modulepath, pc, expression));
            if (pointstatus != Ok) {
                warning += "\nCould not restore a breakpoint at " + source + ":" + string moved + ". " + reason;
            }
        }
    }
    for (; deferred != nil; deferred = tl deferred) {
        saved := hd deferred;
        (pointstatus, reason) := dissetpoint(endpoint, route.commands, route.results, Break,
            reloaddispoint(saved.modulepath, saved.pc, saved.condition));
        if (pointstatus != Ok) {
            warning += "\nCould not restore a breakpoint in " + symbolunhex(saved.modulepath) + ". " + reason;
        }
    }
    if (discontrol(endpoint, route.commands, route.results, request.operation, nil) != Ok) {
        return "DisVM has restarted at entry. The requested command was rejected." + warning;
    }
    result.diagnostic = warning;
    return nil;
}

# EN: Select the explicit workspace recipe; do not infer a project from its current source tab.
# RU: Выбрать явный рецепт рабочей области. Текущая вкладка не определяет проект.
rebuild(endpoint: ref Endpoint, request: Request, result: ref Reply)
{
    result.status = Refused;
    if (endpoint == nil || endpoint.stop == nil) {
        result.diagnostic = "Pause the attached target before rebuilding its applied sources.";
        return;
    }
    tools := load Fircompiler Fircompiler->PATH;
    files := load Idefileops Idefileops->PATH;
    recipe := symbolread("/.flashvm-debug-project");
    if (tools == nil || files == nil || recipe == nil || len recipe > 32768) {
        result.diagnostic = "Configure /.flashvm-debug-project with a build entry and enable the IDE compiler.";
        return;
    }
    (nil, rows) := sys->tokenize(string recipe, "\n");
    fields: list of string;
    count := 0;
    for (; rows != nil; rows = tl rows) {
        (count, fields) = sys->tokenize(hd rows, " \t\r");
        if (count) {
            rows = tl rows;
            break;
        }
    }
    remaining := 0;
    for (rest := rows; rest != nil; rest = tl rest) {
        (words, nil) := sys->tokenize(hd rest, " \t\r");
        remaining += words;
    }
    if (count < 2 || count > 3) {
        result.diagnostic = "Use flash, flash-scene or dis in /.flashvm-debug-project.";
        return;
    }
    kind := hd fields;
    path := hd tl fields;
    pick route := endpoint.target {
    Flash =>
        if (request.point == "instruction" && (request.operation == Step || request.operation == Next)) {
            result.status = Unsupported;
            return;
        }
        bundle: array of byte;
        if (kind == "flash" && count == 2 && !remaining) {
            path = symbolsource(path, "/");
            (status, data) := files->readbytes(sys, path, Fircompiler->MaxFrameSource);
            if (status != Idefileops->Ok) {
                result.diagnostic = "Could not read the configured Flash entry.";
                return;
            }
            for (edits := request.edits; edits != nil; edits = tl edits) {
                if ((hd edits).path != path) {
                    result.diagnostic = "The built-in Flash build accepts one AS2 source entry.";
                    return;
                }
            }
            (bundle, result.diagnostic) = singleflash(tools, path, data);
        } else if (kind == "flash-scene" && count == 3) {
            (bundle, result.diagnostic) = buildflashproject(tools, files, path, hd tl tl fields, rows, request.edits);
        } else {
            result.diagnostic = "Configure flash /entry.as2 or flash-scene /scene.swlp /scripts.txt.";
        }
        if (bundle != nil) {
            result.diagnostic = reloadflash(endpoint, route, request, result, files, bundle);
        } else if (result.diagnostic == nil) {
            result.diagnostic = "The Flash build produced no image.";
        }
    Dis =>
        if (kind == "dis" && (count == 2 || count == 3) && !remaining) {
            path = symbolsource(path, "/");
            (status, data) := files->readbytes(sys, path, Fircompiler->MaxWorkspaceSource);
            if (status != Idefileops->Ok) {
                result.diagnostic = "Could not read the configured Dis entry.";
                return;
            }
            result.diagnostic = reloaddis(endpoint, route, request, result, tools, files, path, data);
        } else {
            result.diagnostic = "Configure dis /entry.b for the attached DisVM.";
        }
    }
    result.status = Ok;
    if (result.diagnostic != nil && result.diagnostic[0] != '\n') {
        result.status = Refused;
    }
}
