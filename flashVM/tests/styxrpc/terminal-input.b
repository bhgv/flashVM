# Copyright (c) 2026 bhgv
# EN: Mount delegated terminal input before the window and start a SWF.
# RU: Смонтировать выданный ввод до появления окна и запустить SWF.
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
    count := sys->readn(source, bytes, len bytes);
    check(count > 8 && count < len bytes && sys->write(target, bytes, count) == count,
        "upload");
    target = sys->open("/flash/.state", Sys->OWRITE);
    bytes = array of byte "start";
    check(target != nil && sys->write(target, bytes, len bytes) == len bytes, "start");
    sys->sleep(1200);
    metadata();
    sys->print("PASS terminal namespace\n");
    sys->sleep(300);
}
