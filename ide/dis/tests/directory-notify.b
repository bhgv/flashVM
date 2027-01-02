# Copyright (c) 2027 bhgv
# EN: Read a real VFS directory invalidation after an external writer changes it.
# RU: Получить событие VFS после изменения каталога внешним процессом.
implement DirectoryNotifyTest;
include "sys.m";
include "draw.m";
include "dirnotify.m";

DirectoryNotifyTest: module
{
    init: fn(nil: ref Draw->Context, nil: list of string); # Test entry / точка входа теста.
};


# EN: Announce readiness after the watch is armed, then block for one record.
# RU: Подтвердить готовность подписки и дождаться одной записи.
init(nil: ref Draw->Context, nil: list of string)
{
    sys := load Sys Sys->PATH;
    notify := load Dirnotify Dirnotify->PATH;
    folder := sys->open("watched", Sys->OREAD);
    events := notify->watch(folder);
    if (events == nil) {
        raise "fail: directory watch";
    }
    sys->print("ready directory watch\n");
    one := array[1] of byte;
    if (sys->read(events, one, len one) != len one) {
        raise "fail: directory notification read";
    }
    sys->print("PASS external directory change notification\n");
}
