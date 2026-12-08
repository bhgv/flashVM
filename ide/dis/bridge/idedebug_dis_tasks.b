# Copyright (c) 2026 bhgv
# EN: Select residents and consume the copied native task registry.
# RU: Выбирать задачи и читать копию нативного реестра.


# EN: Move the inspector to a known PID without issuing a run control.
# RU: Перевести просмотр на известный PID без команды исполнения.
disswitch(endpoint: ref Endpoint, pid: int)
{
    selected: ref DisResident;
    for (saved := endpoint.disresidents; saved != nil; saved = tl saved) {
        if ((hd saved).pid == pid) {
            selected = hd saved;
            break;
        }
    }
    if (selected == nil) {
        selected = ref DisResident(pid, 0, 0, nil, nil, nil);
        endpoint.disresidents = selected :: endpoint.disresidents;
    }
    endpoint.disresident = selected;
    endpoint.pid = pid;
    endpoint.observed = nil;
    endpoint.disframe = nil;
    endpoint.stop = nil;
    endpoint.offset = nil;
}


# EN: Validate a PID against the same supervisor before changing the inspector.
# RU: Проверить PID в том же супервизоре перед сменой задачи просмотра.
disselect(endpoint: ref Endpoint, commands, results: ref Sys->FD, point: string): int
{
    if (!endpoint.distasks) {
        return Unsupported;
    }
    if (!decimal(point) || len point > 10 || int point <= 0 || string int point != point) {
        return Invalid;
    }
    if (disfield(disrpc(endpoint, commands, results, "status " + point), "ok") != "true") {
        return Stale;
    }
    if (int point != endpoint.pid) {
        disswitch(endpoint, int point);
    }
    return Ok;
}


# EN: Copy task rows to the common Watch view and return the count of suspended/stepping owners.
# A refused snapshot returns -1 so the controller can keep an already parked display parked.
# RU: Скопировать строки задач для Watch и вернуть число остановленных или шагающих задач.
# При отказе вернуть -1, чтобы контроллер мог оставить экран на паузе.
disregistry(endpoint: ref Endpoint, commands, results: ref Sys->FD, view: ref Reply): int
{
    view.taskid = string endpoint.pid;
    view.taskflags = 1;
    answer := disrpc(endpoint, commands, results, "tasks " + view.taskid);
    if (disfield(answer, "ok") != "true") {
        view.tasks = endpoint.tasks;
        return -1;
    }
    endpoint.disclockpid = int disfield(answer, "first");
    partial := disfield(answer, "partial") == "true";
    if (partial) {
        view.taskflags |= 2;
    }
    rows := disfield(answer, "tasks");
    (nil, fields) := sys->tokenize(rows, ":;");
    live: list of int;
    while (fields != nil && tl fields != nil) {
        pid := hd fields;
        state := hd tl fields;
        view.tasks += pid + " " + state + "\n";
        live = int pid :: live;
        fields = tl tl fields;
    }
    if (!partial && endpoint.tasks != view.tasks) {
        dispruneretired(endpoint, live);
    }
    return int disfield(answer, "busy");
}


# EN: Drop saved UI settings for withdrawn residents using a complete list.
# RU: Удалить настройки завершившихся задач по полному списку.
dispruneretired(endpoint: ref Endpoint, live: list of int)
{
    kept: list of ref DisResident;
    for (saved := endpoint.disresidents; saved != nil; saved = tl saved) {
        resident := hd saved;
        if (resident == endpoint.disresident) {
            kept = resident :: kept;
            continue;
        }
        for (pids := live; pids != nil; pids = tl pids) {
            if (hd pids == resident.pid) {
                kept = resident :: kept;
                break;
            }
        }
    }
    endpoint.disresidents = kept;
}
