# Copyright (c) 2026 bhgv
# EN: Mount an independent terminal and wait for the AVM2 trace.
# RU: Смонтировать независимый терминал и ждать trace AVM2.
implement TerminalInput;
include "sys.m";

TerminalInput: module {init: fn();};
sys: Sys; # Native namespace authority.


# EN: Check operation and include the namespace error.
# RU: Проверить операцию и сообщить ошибку пространства имён.
check(ok: int, phase: string)
{
    if (!ok) {
        raise sys->sprint("%s: %r", phase);
    }
}


# EN: Read provider metadata; independent of the movie's pending data read.
# RU: Прочитать метаданные независимо от ожидающего чтения фильма.
metadata()
{
    fd := sys->open("/terminal-input/inputctl", Sys->OREAD);
    bytes := array[128] of byte;
    check(fd != nil && sys->read(fd, bytes, len bytes) == 20 &&
        string bytes[:20] == "enc dvi1\ncontacts 2\n", "terminal metadata");
}


# EN: Send the test's preframed movie and start the owner.
# RU: Передать SWF с подготовленной длиной и запустить владельца.
init()
{
    sys = load Sys Sys->PATH;
    metadata();
    source := sys->open("probe.frame", Sys->OREAD);
    target := sys->open("/flash/.upload", Sys->OWRITE);
    bytes := array[4096] of byte;
    check(source != nil && target != nil, "open upload");
    for (;;) {
        count := sys->read(source, bytes, len bytes);
        check(count >= 0, "source read");
        if (count == 0)
            break;
        check(sys->write(target, bytes, count) == count, "upload");
    }
    target = nil;
    target = sys->open("/flash/.state", Sys->OWRITE);
    bytes = array of byte "start";
    check(target != nil && sys->write(target, bytes, len bytes) == len bytes, "start");
    target = nil;
    for (i := 0; i < 500; i++) {
        done := sys->open("complete", Sys->OREAD);
        if (done != nil) {
            metadata();
            state := sys->open("/flash/.state", Sys->OREAD);
            bytes = array[8192] of byte;
            check(state != nil, "open stats");
            count := sys->readn(state, bytes, len bytes);
            check(count > 0, "read stats");
            sys->print("%s", string bytes[:count]);
            sys->print("PASS paired AVM2 namespace\n");
            return;
        }
        sys->sleep(20);
    }
    check(0, "AVM2 trace timed out");
}
