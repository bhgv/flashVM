# Copyright (c) 2026 bhgv
# EN: Inspect and select one stack frame at an exact retained Dis stop.
# RU: Читать и выбирать кадр стека конкретной остановки Dis.

DisFrameLimit: con 8; # Frame snapshots in the IDE's visible stack page.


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
    answer := disrpc(endpoint, commands, results, "watch-edit " + string endpoint.pid + " " +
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
    graph := disrpc(endpoint, commands, results, "watch " + suffix);
    if (disfield(graph, "ok") != "true" || disfield(graph, "steps") != endpoint.stop) {
        endpoint.observed = nil;
        return;
    }
    locals := disrpc(endpoint, commands, results, "locals " + suffix);
    copied := disfield(locals, "steps");
    if (disfield(locals, "ok") == "true" && (copied == endpoint.stop || (!endpoint.distasks && copied == nil))) {
        view.data = "#" + string frame + " " + disfield(locals, "locals");
    }
    view.watch = ref Watch(disfield(graph, "graph"), disfield(graph, "partial") == "true",
        symbols[frame], disstopkey(endpoint), nil, string frame + " " + captions, disfield(graph, "writable") == "true");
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
