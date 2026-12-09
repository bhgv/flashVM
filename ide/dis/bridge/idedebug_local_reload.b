# Copyright (c) 2026 bhgv
# EN: Replace an IDE-owned Dis run from an applied source snapshot.
# RU: Заменить локальную отлаживаемую задачу Dis по применённому снимку.


# EN: Exchange a replacement phase with the borrowed live console owner.
# RU: Согласовать фазу замены с заимствованным владельцем консоли.
localphase(run: chan of LocalRequest, op: int, key: string, image, symbols: array of byte): LocalReply
{
    reply := chan[1] of LocalReply;
    run <-= LocalRequest(op, key, image, symbols, reply);
    return <-reply;
}


# EN: Install the old root's exact source points on the paused candidate. Return skipped locations.
# RU: Установить точки исходника прежнего корня на остановленном кандидате. Вернуть пропущенные позиции.
localpoints(old, candidate: ref Endpoint, edits: list of ref Edit): string
{
    scripts := load Limboscript Limboscript->PATH;
    root := old.disrootimage;
    if (root == nil) {
        root = disfield(old.disframe, "pathhex");
    }
    (map, name, anchor, count) := dispointdata(old, root);
    warning := "";
    residents := old.disresidents;
    if (old.disresident != nil) {
        residents = old.disresident :: residents;
    }
    installed: list of ref DisPoint;
    for (; residents != nil; residents = tl residents) {
        for (points := (hd residents).points; points != nil; points = tl points) {
            point := hd points;
            repeated := 0;
            for (known := installed; known != nil; known = tl known) {
                if ((hd known).modulepath == point.modulepath && (hd known).pc == point.pc) {
                    repeated = 1;
                    break;
                }
            }
            if (repeated) {
                continue;
            }
            source := point.source;
            line := point.line;
            if (source == nil && point.modulepath == root) {
                (source, line) = dispointlocation(scripts, map, name, anchor, point.pc, count, 1);
            }
            location := reloaddispoint(point.modulepath, point.pc, point.condition);
            if (source != nil && line > 0) {
                for (moves := edits; moves != nil; moves = tl moves) {
                    edit := hd moves;
                    if (source == edit.path) {
                        line = reloadtextline(edit.before, edit.after, line);
                        break;
                    }
                }
                location = "line " + string line + " " + source;
                if (point.condition != nil) {
                    location = "if " + location[5:] + "\t" + point.condition;
                }
            }
            (status, reason) := dissetpoint(candidate, nil, nil, Break, location);
            if (status == Ok) {
                installed = point :: installed;
            } else {
                warning += "\nCould not restore a breakpoint at " + source + ":" + string line + ". " + reason;
            }
        }
    }
    return warning;
}


# EN: Build the borrowed applied snapshot, prepare a paused entry and commit its console only after attachment.
# RU: Собрать заимствованный снимок, подготовить остановленный вход и переключить консоль после подключения.
rebuildlocal(old: ref Endpoint, request: Request, result: ref Reply): ref Endpoint
{
    pick route := old.target {
    Dis =>
        return rebuildlocalrun(old, route, request, result);
    }
    return old;
}


# EN: Rebuild one already identified local Dis route and return the admitted endpoint.
# RU: Пересобрать выбранный локальный маршрут Dis и вернуть принятый сеанс.
rebuildlocalrun(old: ref Endpoint, route: ref Target.Dis, request: Request, result: ref Reply): ref Endpoint
{
    result.status = Refused;
    result.diagnostic = "Pause the local Dis task before rebuilding.";
    if (old.stop == nil) {
        return old;
    }
    if (route.localrun == nil) {
        result.diagnostic = "Local reload requires its run console.";
        return old;
    }
    edit := hd request.edits;
    compiler := load Fircompiler Fircompiler->PATH;
    if (compiler == nil) {
        result.diagnostic = "The Limbo compiler is unavailable.";
        return old;
    }
    includes := array[len tl request.edits] of (string, array of byte);
    index := 0;
    for (files := tl request.edits; files != nil; files = tl files) {
        file := hd files;
        includes[index++] = (file.path, array of byte file.after);
    }
    (status, image, symbols, diagnostic, nil, nil, nil, nil, nil, nil) :=
        compiler->compileworkspace(0, array of byte edit.after, edit.path, includes);
    if (status != Fircompiler->Ok || image == nil || symbols == nil) {
        result.diagnostic = diagnostic;
        return old;
    }
    prepared := localphase(route.localrun, PrepareLocal, route.localkey, image, symbols);
    if (prepared.pid <= 0) {
        result.diagnostic = "The replacement Dis task could not be started.";
        return old;
    }
    candidate := attach(ref Target.Dis(nil, nil, prepared.pid, nil, prepared.key, route.localrun), old.display, old.disgeneration);
    if (candidate != nil) {
        snapshot := ref Reply;
        for (attempt := 0; attempt < 100; attempt++) {
            inspect(candidate, snapshot, 0);
            if (candidate.stop != nil && candidate.disrootimage != nil) {
                break;
            }
            sys->sleep(5);
        }
    }
    if (candidate == nil || candidate.stop == nil || candidate.disrootimage == nil) {
        localphase(route.localrun, AbortLocal, prepared.key, nil, nil);
        result.diagnostic = "The new Dis task did not reach its entry stop.";
        return old;
    }
    warning := localpoints(old, candidate, request.edits);
    candidate.dispages = moveddispages(old.dispages, route.pid, prepared.pid);
    committed := localphase(route.localrun, CommitLocal, prepared.key, nil, nil);
    if (committed.pid != prepared.pid) {
        localphase(route.localrun, AbortLocal, prepared.key, nil, nil);
        result.diagnostic = "The console refused the prepared Dis task.";
        return old;
    }
    # EN: Publish the accepted catalog even if its native revision did not change during validation.
    # RU: Опубликовать принятый каталог, даже если его ревизия не менялась при проверке.
    candidate.discatalogrev = nil;
    result.reloaded = 1;
    result.status = Ok;
    result.diagnostic = warning;
    if (request.operation == Continue || request.operation == ContinueAll) {
        result.status = discontrol(candidate, nil, nil, Continue, "");
        if (result.status != Ok) {
            result.diagnostic = "The replacement task is stopped at entry. Continue was rejected." + warning;
        }
    }
    return candidate;
}
