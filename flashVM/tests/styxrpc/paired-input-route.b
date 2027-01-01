# Copyright (c) 2026 bhgv
# EN: Switch input authority on the real paired control file, including pause.
# RU: Сменить источник ввода через настоящее управление, включая паузу.
implement InputRoute;
include "sys.m";

InputRoute: module {init: fn();};
sys: Sys; # Mounted namespace authority.


# EN: Fail with the actual VFS error.
# RU: Сообщить действительную ошибку VFS.
check(ok: int, phase: string)
{
    if (!ok) {
        raise sys->sprint("%s: %r", phase);
    }
}


# EN: Read the immutable status from a newly opened fid.
# RU: Прочитать неизменяемый снимок из вновь открытого fid.
snapshot(): string
{
    fd := sys->open("/flash/.state", Sys->OREAD);
    bytes := array[8192] of byte;
    check(fd != nil, "open state");
    count := sys->readn(fd, bytes, len bytes);
    check(count > 0, "read state");
    return string bytes[:count];
}


# EN: Match an entire field line; distinguish route and requested route.
# RU: Сверить целую строку поля, не смешивать маршрут и запрос.
has(text, field: string): int
{
    for (i := 0; i + len field <= len text; i++) {
        if ((i == 0 || text[i-1] == '\n') && text[i:i+len field] == field) {
            return 1;
        }
    }
    return 0;
}


# EN: Poll verified route and state rather than sleeping for a guessed delay.
# RU: Опросить проверенные маршрут и статус вместо произвольной задержки.
await(route, status: string)
{
    for (i := 0; i < 500; i++) {
        text := snapshot();
        if (has(text, "input.route=" + route + "\n") &&
            has(text, "input.state=" + status + "\n")) {
            return;
        }
        sys->sleep(10);
    }
    check(0, "route timeout " + route + " " + status);
}


# EN: Write one command at offset zero on a fresh controller fid.
# RU: Записать одну команду со смещения ноль в новом fid управления.
command(word: string, accepted: int)
{
    fd := sys->open("/flash/.state", Sys->OWRITE);
    check(fd != nil, "open command");
    bytes := array of byte word;
    count := sys->write(fd, bytes, len bytes);
    check((accepted && count == len bytes) || (!accepted && count < 0), word);
}


# EN: Wait for an external trace marker acknowledged in the namespace.
# RU: Ждать подтверждения наблюдённого trace в пространстве имён.
marker(name: string)
{
    for (i := 0; i < 500; i++) {
        fd := sys->open(name, Sys->OREAD);
        if (fd != nil) {
            return;
        }
        sys->sleep(10);
    }
    check(0, "marker " + name);
}


# EN: Copy counted movie data across actual VFS and start the owner.
# RU: Передать префреймленный фильм через VFS и запустить владельца.
upload()
{
    source := sys->open("probe.frame", Sys->OREAD);
    target := sys->open("/flash/.upload", Sys->OWRITE);
    bytes := array[4096] of byte;
    check(source != nil && target != nil, "upload fids");
    for (;;) {
        count := sys->read(source, bytes, len bytes);
        check(count >= 0, "read movie");
        if (count == 0) {
            break;
        }
        check(sys->write(target, bytes, count) == count, "write movie");
    }
}


# EN: Report status phases and prove pause defers a requested handover.
# RU: Сообщить фазы и проверить отложенную смену во время паузы.
init()
{
    sys = load Sys Sys->PATH;
    await("flashvm", "local");
    filtered := has(snapshot(), "input.disvm.grant=keyboard,mouse\n");
    if (filtered) {
        command("input disvm touch", 0);
        command("input disvm keyboard,keyboard", 0);
        command("input disvm ", 0);
        command("input disvm keyboard,mouse,touch", 0);
        check(has(snapshot(), "input.requested=flashvm\n"), "rejected request unchanged");
    }
    command("input invalid", 0);
    command("input flashvm", 1);
    upload();
    command("start", 1);
    marker("ready");
    command("input disvm", 1);
    await("disvm", "ready");
    marker("first");
    command("pause", 1);
    if (filtered) {
        command("input disvm keyboard", 1);
        command("input disvm keyboard,touch", 0);
        await("disvm", "switching");
        paused := snapshot();
        check(has(paused, "input.disvm.kinds=keyboard,mouse\n") &&
              has(paused, "input.disvm.requested=keyboard\n") &&
              has(paused, "state=paused\n"), "paused kind fence");
        command("start", 1);
        await("disvm", "ready");
        check(has(snapshot(), "input.disvm.kinds=keyboard\n"), "keyboard only");
        command("input disvm keyboard", 1);
        marker("second");
        command("input flashvm", 1);
        await("flashvm", "local");
        sys->print("PASS input route round trip with live keyboard filter\n");
        marker("done");
        return;
    }
    command("input flashvm", 1);
    await("disvm", "switching");
    text := snapshot();
    check(has(text, "input.requested=flashvm\n") && has(text, "state=paused\n"), "paused route fence");
    command("start", 1);
    await("flashvm", "local");
    marker("localagain");
    command("input disvm", 1);
    await("disvm", "ready");
    marker("second");
    command("input flashvm", 1);
    await("flashvm", "local");
    sys->print("PASS input route round trip\n");
    marker("done");
}
