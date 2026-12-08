# Copyright (c) 2026 bhgv
# EN: Upload a separate debugger fixture before launching the stock paired IDE.
# RU: Загрузить отдельную отладочную сцену и запустить штатную парную IDE.
implement CatalogDesktop;
include "sys.m";

CatalogDesktop: module { init: fn(); };
PairedDesktop: module { init: fn(); };

# EN: Stage the test movie at the debugger capability, then start the normal UI.
# RU: Передать тестовый SWF через канал цели и запустить обычный просмотр.
init()
{
    sys := load Sys Sys->PATH;
    file := sys->open("/debug.swf", Sys->OREAD);
    target := sys->open("/debug-target/.upload", Sys->OWRITE);
    data := array[4096] of byte;
    if (file == nil || target == nil || (size := sys->readn(file, data[4:], len data-4)) <= 0 ||
        size >= len data-4) {
        raise sys->sprint("fail: catalog fixture: %r");
    }
    data[0] = byte (size >> 24);
    data[1] = byte (size >> 16);
    data[2] = byte (size >> 8);
    data[3] = byte size;
    if (sys->write(target, data, size+4) != size+4) {
        raise sys->sprint("fail: catalog upload: %r");
    }
    file = nil;
    target = nil;
    desktop := load PairedDesktop "desktop-paired.dis";
    if (desktop == nil) {
        raise sys->sprint("fail: paired desktop: %r");
    }
    desktop->init();
}
