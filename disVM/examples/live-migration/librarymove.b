# Copyright (c) 2026 bhgv
# EN: Resume with an already loaded Styx library import.
# RU: Возобновить работу с уже загруженным импортом библиотеки Styx.
implement LibraryMigration;
include "sys.m";
include "compute.m";

LibraryMigration: module { init: fn(); };

# EN: Retain the checked import table and use the same mounted library path after the move.
# RU: Удержать проверенную таблицу импорта и использовать тот же путь библиотеки после переноса.
init()
{
    sys := load Sys Sys->PATH;
    remote := load Compute "/libraries/mounted/move.dis";
    if (remote == nil || remote->compute(2) != 11)
        raise sys->sprint("source library unavailable: %r");
    sys->print("mounted library ready\n");
    local := 3;
    for (i := 0; i < 250000; i++)
        local += 2;
    if (remote->compute(4) != 17 || local != 500003)
        raise sys->sprint("restored library unavailable: %r");
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    if (result == nil || sys->fprint(result, "restored remote library\n") != 24)
        raise "cannot report restored library";
}
