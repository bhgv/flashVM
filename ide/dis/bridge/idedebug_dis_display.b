# Copyright (c) 2026 bhgv
# EN: Follow a Dis target using the ordinary clock controls of a delegated SWF player.
# RU: Синхронизировать цель Dis с обычными командами тактирования выделенного SWF-плеера.

DisplayPaused: con 1; # Timeline clock is parked.
DisplayRunning: con 2; # Timeline clock may advance.


# EN: Validate the optional literal path supplied at attachment. No fallback is inferred.
# RU: Проверить необязательный путь, выданный при подключении. Запасной путь не подставляется.
disdisplaypath(path: string): string
{
    n := len path;
    if (n <= 7 || n > 1024 || path[0] != '/' || path[n-7:] != "/.state") {
        return nil;
    }
    for (i := 0; i < n; ++i) {
        if (path[i] < ' ') {
            return nil;
        }
    }
    return path;
}


# EN: Apply an idempotent clock transition and cache it only after acknowledgement.
# RU: Переключить тактирование и сохранить режим только после подтверждения.
disdisplayclock(endpoint: ref Endpoint, mode: int)
{
    if ((endpoint.display == nil && !endpoint.displaynative) || endpoint.displaymode == mode) {
        return;
    }
    verb := "pause";
    if (mode == DisplayRunning) {
        verb = "start";
    }
    endpoint.displaymode = 0;
    accepted := 0;
    if (endpoint.display != nil) {
        accepted = flashcommand(endpoint.display, verb);
    } else {
        pick route := endpoint.target {
        Dis =>
            reply := disrpc(endpoint, route.commands, route.results, "display " + string endpoint.pid + " " + verb);
            accepted = disfield(reply, "ok") == "true";
        }
    }
    if (accepted) {
        endpoint.displaymode = mode;
    }
}


# EN: Mirror the supervisor's authoritative state before copying frames for the desktop.
# RU: Синхронизировать режим по ответу супервизора до копирования кадров для IDE.
disdisplayfollow(endpoint: ref Endpoint, state: string, requested, retained: int): string
{
    if (endpoint.display == nil && !endpoint.displaynative) {
        return "";
    }
    if (retained) {
        endpoint.displaystep = 0;
    }
    mode := DisplayPaused;
    if (state == "running" && !requested && !retained && !endpoint.displaystep) {
        mode = DisplayRunning;
    }
    disdisplayclock(endpoint, mode);
    case endpoint.displaymode {
    DisplayPaused =>
        return "Display: paused";
    DisplayRunning =>
        return "Display: running";
    * =>
        return "Display: control unavailable";
    }
}
