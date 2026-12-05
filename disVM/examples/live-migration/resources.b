# Copyright (c) 2026 bhgv
# EN: Move across a module call while keeping open resources and a variable grant.
# RU: Перенести межмодульный вызов вместе с открытым файлом и выдачей переменной.
implement ResourceMigration;
include "sys.m";
include "vfsnative.m";
include "resourcework.m";

ResourceMigration: module { init: fn(); };

# EN: Verify alias order, independent module data and the source's variable directory.
# RU: Проверить общий курсор, независимые данные экземпляров и каталог переменных.
init()
{
    sys := load Sys Sys->PATH;
    worker := load Resourcework Resourcework->PATH;
    separate := load Resourcework Resourcework->PATH;
    if (worker == nil || separate == nil)
        raise "cannot load migration resource library";
    vfs := load Vfsnative Vfsnative->PATH;
    if (vfs == nil || vfs->mountvolume("/vars.db", "/.var", 1) != 0)
        raise sys->sprint("cannot mount source variables: %r");
    counter := sys->create("/.var/counter", Sys->OWRITE, 8r666);
    if (counter == nil || sys->fprint(counter, "styx-var") != 8)
        raise "cannot create source variable";
    counter = nil;
    sock := sys->open("/.fd/3", Sys->ORDWR);
    fd := sock;
    if (fd == nil)
        fd = sys->open("/cursor.txt", Sys->OREAD);
    if (fd == nil)
        raise "cannot open original cursor";
    alias := sys->fildes(fd.fd);
    prefix := array[2] of byte;
    if (alias == nil || sys->read(fd, prefix, 2) != 2 || string prefix != "AB")
        raise "cannot position original cursor";

    first := worker->start(sys, fd);
    tail := array[1] of byte;
    if (first != 'C' || sys->read(alias, tail, 1) != 1 || tail[0] != byte 'D' ||
        worker->value() != 500017 || separate->value() != 0)
        raise "cursor or module instance changed";
    if (sock != nil && sys->fprint(sock, "OK") != 2)
        raise "cannot reply through original socket";
    value := sys->open("/.prog/.self/.var/counter", Sys->ORDWR);
    bytes := array[16] of byte;
    if (value == nil || sys->read(value, bytes, 8) != 8 || string bytes[0:8] != "styx-var")
        raise "missing original variable grant";
    if (sys->seek(value, big 0, Sys->SEEKSTART) != big 0 ||
        sys->fprint(value, "movedvar") != 8)
        raise "cannot write through original variable grant";
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    if (result == nil || sys->fprint(result, "shared cursor and vars\n") != 23)
        raise "cannot report restored resource identity";
}
