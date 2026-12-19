# Copyright (c) 2026 bhgv
# EN: Inspect and select one stack frame at an exact retained Dis stop.
# RU: Читать и выбирать кадр стека конкретной остановки Dis.

DisFrameLimit: con 8; # Frame snapshots in the IDE's visible stack page.


# EN: Remember one successfully read range without owning any native reference.
# RU: Хранить один прочитанный диапазон без нативных ссылок.
DisPage: adt
{
    pid: int; # Resident whose locals own this watched path.
    scope: string; # Exact named frame and source identity.
    path: string; # Hex-encoded segments relative to the frame.
    start: string; # Decimal first index in the copied page.
};


# EN: Keep the newest explicit range requests for copying together with subsequent stops.
# RU: Хранить последние запрошенные диапазоны для копирования вместе со следующими остановками.
rememberdispage(endpoint: ref Endpoint, path, start: string)
{
    if (endpoint.dispagecontext == "") {
        return;
    }
    recent := ref DisPage(endpoint.pid, endpoint.dispagecontext, path, start);
    pages := array[8] of ref DisPage;
    count := 0;
    for (old := endpoint.dispages; old != nil && count < len pages - 1; old = tl old) {
        page := hd old;
        if (page.pid != recent.pid || page.scope != recent.scope || page.path != path || page.start != start) {
            pages[count] = page;
            ++count;
        }
    }
    next: list of ref DisPage;
    while (count > 0) {
        --count;
        next = pages[count] :: next;
    }
    endpoint.dispages = recent :: next;
}


# EN: Keep the replaced root's named ranges in their original order under the new task ID.
# RU: Перенести именованные диапазоны прежнего корня на новую задачу в прежнем порядке.
moveddispages(pages: list of ref DisPage, previous, replacement: int): list of ref DisPage
{
    moved: list of ref DisPage;
    for (; pages != nil; pages = tl pages) {
        page := hd pages;
        if (page.pid == previous) {
            moved = ref DisPage(replacement, page.scope, page.path, page.start) :: moved;
        }
    }
    restored: list of ref DisPage;
    for (; moved != nil; moved = tl moved) {
        restored = hd moved :: restored;
    }
    return restored;
}


# EN: Retry a retained Watch request only when the supervisor reports a busy graph guard.
# Edits carry the original stop, frame and expected value on every attempt.
# RU: Повторить запрос Watch, только если супервизор сообщил о занятой защите графа.
# При каждой попытке записи сохраняются исходные остановка, кадр и ожидаемое значение.
watchrequest(endpoint: ref Endpoint, commands, results: ref Sys->FD, command: string): string
{
    reply := disrpc(endpoint, commands, results, command);
    for (attempt := 0; attempt < 4 && disfield(reply, "error") == "busy"; ++attempt) {
        sys->sleep(4);
        reply = disrpc(endpoint, commands, results, command);
    }
    return reply;
}


# EN: Read the requested page at the retained stop.
# RU: Прочитать выбранную страницу в удерживаемой остановке.
readwatchpage(endpoint: ref Endpoint, commands, results: ref Sys->FD, suffix, start, path: string): string
{
    return watchrequest(endpoint, commands, results, "watch-page " + suffix + " " + endpoint.stop + " " + start + " " + path);
}


# EN: Copy requested pages from this retained named frame with the ordinary Watch graph budget.
# RU: Скопировать запрошенные страницы удерживаемого именованного кадра в пределах объёма Watch.
disreplaypages(endpoint: ref Endpoint, commands, results: ref Sys->FD, suffix: string): string
{
    copied := "";
    for (pages := endpoint.dispages; pages != nil; pages = tl pages) {
        page := hd pages;
        if (page.pid != endpoint.pid || page.scope != endpoint.dispagecontext) {
            continue;
        }
        reply := readwatchpage(endpoint, commands, results, suffix, page.start, page.path);
        next := disfield(reply, "next");
        if (disfield(reply, "ok") != "true" || disfield(reply, "steps") != endpoint.stop || !decimal(next)) {
            continue;
        }
        exact := "0";
        if (disfield(reply, "exact") == "true") {
            exact = "1";
        }
        rows := page.path + " " + page.start + " " + next + " " + exact + "\t" + disfield(reply, "graph");
        if (len copied + len rows + 1 <= 6000) {
            if (copied == "") {
                copied = rows;
            } else {
                copied = rows + "\n" + copied;
            }
        }
    }
    return copied;
}


# EN: Forward a page only through the session that supplied its object and retained stop.
# RU: Передать запрос страницы через сеанс, предоставивший объект и удерживаемую остановку.
watchpage(endpoint: ref Endpoint, point: string, result: ref Reply)
{
    if (endpoint != nil) {
        pick route := endpoint.target {
        Dis =>
            diswatchpage(endpoint, route.commands, route.results, point, result);
            return;
        }
    }
    flashwatchpage(endpoint, point, result);
}


# EN: Validate an exact Dis stop/frame and return copied page rows on the standard Watch channel.
# RU: Проверить точную остановку и кадр Dis, вернуть строки страницы по штатному каналу Watch.
diswatchpage(endpoint: ref Endpoint, commands, results: ref Sys->FD, point: string, result: ref Reply)
{
    result.status = Invalid;
    (count, parts) := sys->tokenize(point, " ");
    if (count != 5 || len point > 840) {
        return;
    }
    pid := hd parts;
    stopframe := hd tl parts;
    identity := hd tl tl parts;
    cursor := hd tl tl tl parts;
    path := hd tl tl tl tl parts;
    if (!decimal(pid) || !decimal(identity) || !decimal(cursor) || len cursor > 10 || len path > 728) {
        return;
    }
    for (at := 0; at < len path; ++at) {
        ch := path[at];
        if (ch != '/' && (ch < '0' || ch > '9') && (ch < 'a' || ch > 'f')) {
            return;
        }
    }
    result.watch = ref Watch(nil, 0, nil, nil, point + " 0 -1\tThe selected stop or frame changed.", nil, 0, nil);
    result.status = Stale;
    resident := endpoint.disresident;
    if (endpoint.stop == nil || resident == nil || resident.stop != endpoint.stop ||
        pid != string endpoint.pid || stopframe != disstopkey(endpoint) + "/" + string resident.frame) {
        return;
    }
    reply := readwatchpage(endpoint, commands, results, pid + " " + string resident.frame, cursor, path);
    next := disfield(reply, "next");
    if (disfield(reply, "ok") != "true" || disfield(reply, "steps") != endpoint.stop || !decimal(next)) {
        result.status = Refused;
        problem := disfield(reply, "error");
        if (problem == "" || len problem > 80) {
            problem = "No matching array page was returned.";
        }
        result.watch.page = point + " 0 -1\t" + problem;
        return;
    }
    exact := "0";
    if (disfield(reply, "exact") == "true") {
        exact = "1";
    }
    result.watch.page = point + " " + next + " " + exact + "\t" + disfield(reply, "graph");
    rememberdispage(endpoint, path, cursor);
    result.status = Ok;
}


# EN: Form a frame request key for this session incarnation, resident and stop.
# RU: Составить ключ выбора кадра из поколения сеанса, задачи и остановки.
disstopkey(endpoint: ref Endpoint): string
{
    return string endpoint.disgeneration + ":" + string endpoint.pid + ":" + endpoint.stop;
}


# EN: Accept only a checked frame at the exact stop sent to the view.
# RU: Принять только проверенный кадр остановки, переданной в представление.
disselectframe(endpoint: ref Endpoint, commands, results: ref Sys->FD, point: string): int
{
    (n, fields) := sys->tokenize(point, " ");
    if (n != 2 || !decimal(hd tl fields) || len hd tl fields > 2) {
        return Invalid;
    }
    frame := int hd tl fields;
    resident := endpoint.disresident;
    if (endpoint.stop == nil || hd fields != disstopkey(endpoint) || resident.stop != endpoint.stop) {
        return Stale;
    }
    if (frame >= resident.depth) {
        return Refused;
    }
    status := disrpc(endpoint, commands, results, "status " + string endpoint.pid);
    if (disfield(status, "retained") != "true" || disfield(status, "steps") != endpoint.stop) {
        return Stale;
    }
    resident.frame = frame;
    return Ok;
}


# EN: Resolve an exact UI stop/frame and forward the bounded compare-and-set request.
# RU: Проверить точную остановку и кадр интерфейса и передать условную запись.
diswatchwrite(endpoint: ref Endpoint, commands, results: ref Sys->FD, point: string): (int, string)
{
    if (len array of byte point > 960) {
        return (Invalid, "Watch edit is too long.");
    }
    (n, fields) := sys->tokenize(point, " ");
    if (n != 5) {
        return (Invalid, "Invalid Watch field.");
    }
    stop := hd fields;
    frame := hd tl fields;
    resident := endpoint.disresident;
    if (endpoint.stop == nil || stop != disstopkey(endpoint) ||
        resident == nil || resident.stop != endpoint.stop || frame != string resident.frame) {
        return (Stale, "The selected stop or frame changed.");
    }
    path := hd tl tl fields;
    expected := hd tl tl tl fields;
    value := hd tl tl tl tl fields;
    answer := watchrequest(endpoint, commands, results, "watch-edit " + string endpoint.pid + " " +
        frame + " " + endpoint.stop + " " + path + " " + expected + " " + value);
    if (disfield(answer, "ok") != "true") {
        reason := disfield(answer, "error");
        if (reason == "") {
            reason = "The Dis debugger rejected the value.";
        }
        return (Refused, reason);
    }
    return (Ok, nil);
}


# EN: Render a bounded call stack and the selected frame's graph for this stop only.
# RU: Показать ограниченный стек и граф выбранного кадра только этой остановки.
disstack(endpoint: ref Endpoint, commands, results: ref Sys->FD, view: ref Reply)
{
    resident := endpoint.disresident;
    endpoint.dispagecontext = "";
    if (resident.stop != endpoint.stop) {
        resident.frame = 0;
        resident.stop = endpoint.stop;
    }
    frames := array[DisFrameLimit] of string;
    symbols := array[DisFrameLimit] of string;
    captions := "";
    pid := string endpoint.pid;
    depth := 0;
    for (; depth < len frames; ++depth) {
        row := disrpc(endpoint, commands, results, "backtrace " + pid + " " + string depth);
        if (disfield(row, "ok") != "true" || disfield(row, "steps") != endpoint.stop) {
            break;
        }
        frames[depth] = row;
        disrememberframe(endpoint, row);
        symbols[depth] = dissymbols(endpoint, row);
        captions += symbolhex(disframecaption(row, symbols[depth])) + ",";
    }
    resident.depth = depth;
    if (depth == 0) {
        endpoint.disframe = nil;
        endpoint.observed = nil;
        return;
    }
    endpoint.disframe = frames[0];
    if (resident.frame >= depth) {
        resident.frame = 0;
    }
    frame := resident.frame;
    for (i := 0; i < depth; ++i) {
        marker := "  ";
        if (i == frame) {
            marker = "> ";
        }
        view.stack += marker + "#" + string i + " " + disframecaption(frames[i], symbols[i]) + "\n";
    }
    suffix := pid + " " + string frame;
    graph := watchrequest(endpoint, commands, results, "watch " + suffix);
    if (disfield(graph, "ok") != "true" || disfield(graph, "steps") != endpoint.stop) {
        endpoint.observed = nil;
        return;
    }
    locals := disrpc(endpoint, commands, results, "locals " + suffix);
    copied := disfield(locals, "steps");
    if (disfield(locals, "ok") == "true" && (copied == endpoint.stop || (!endpoint.distasks && copied == nil))) {
        view.data = "#" + string frame + " " + disfield(locals, "locals");
    }
    (count, location) := sys->tokenize(symbols[frame], " ");
    replay := "";
    if (count == 5) {
        endpoint.dispagecontext = string frame + "/" + hd tl tl location + "/" + hd tl tl tl location;
        replay = disreplaypages(endpoint, commands, results, suffix);
    }
    view.watch = ref Watch(disfield(graph, "graph"), disfield(graph, "partial") == "true",
        symbols[frame], disstopkey(endpoint), nil, string frame + " " + captions, disfield(graph, "writable") == "true", replay);
}


# EN: Caption a copied frame using its symbolic function and line when available.
# RU: Подписать копию кадра именем функции и строкой при наличии символов.
disframecaption(frame, symbols: string): string
{
    modulepath := symbolunhex(disfield(frame, "namehex"));
    (n, parts) := sys->tokenize(symbols, " ");
    if (n == 5) {
        name := symbolunhex(hd tl tl tl parts);
        if (name != nil && name != "-") {
            return modulepath + "." + name + ":" + hd parts;
        }
    }
    return modulepath + " @" + disfield(frame, "sourcepc");
}
