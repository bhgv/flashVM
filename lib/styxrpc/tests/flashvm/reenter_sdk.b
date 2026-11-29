# Copyright (c) 2026 bhgv
# EN: Keep DisVM available for the independent SDK until its scalar calls are checked.
# RU: Удерживать DisVM для независимого SDK до проверки его скалярных вызовов.
implement Sdk;
include "sys.m";

Sdk: module { init: fn(); };


# EN: Wait at most ten seconds for the SDK to close its module and mark success.
# RU: Ждать до десяти секунд, пока SDK закроет модуль и отметит успех.
init()
{
    sys := load Sys Sys->PATH;
    ready := sys->open("/sdk-done", Sys->OWRITE);
    signal := array[] of {byte 'r'};
    if (ready == nil || sys->write(ready, signal, 1) != 1) {
        raise "cannot signal readiness to the SDK";
    }
    bytebuf := array[1] of byte;
    began := sys->millisec();
    while (sys->millisec() - began < 10000) {
        marker := sys->open("/sdk-done", Sys->OREAD);
        if (marker != nil && sys->read(marker, bytebuf, 1) == 1 && bytebuf[0] == byte '1') {
            sys->print("PASS DisVM observed the C SDK cleanup\n");
            return;
        }
        sys->sleep(5);
    }
    raise "missing C SDK scalar reentry confirmation";
}
