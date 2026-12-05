# Copyright (c) 2026 bhgv
# EN: Resume two dedicated residents with a shared buffered channel and aliased array view.
# RU: Возобновить двух выделенных резидентов с общим буферизированным каналом и срезом.
implement GroupMigration;
include "sys.m";
include "processctl.m";

GroupMigration: module { init: fn(); };

# EN: Preserve the queued prefix and both process identities in one shared descriptor view.
# RU: Сохранить очередной элемент и оба PID в группе с общей таблицей дескрипторов.
init()
{
    sys := load Sys Sys->PATH;
    control := load Processctl Processctl->PATH;
    original := control->pid();
    values := array[8] of byte;
    window := values[2:5];
    values[3] = byte 17;
    queue := chan[2] of int;
    identity := chan of int;
    queue <-= 9;
    spawn producer(control, queue, identity, window);
    child := <-identity;
    sys->print("mounted group ready\n");
    while (sys->open("/proceed", Sys->OREAD) == nil) {
        sys->sleep(20);
    }
    local := 1;
    for (i := 0; i < 250000; i++)
        local += 3;
    first := <-queue;
    second := <-queue;
    if (first != 9 || second != 87 || local != 750001 || values[3] != byte 42)
        raise "group data differed after activation";
    if (control->pid() != original || <-identity != child || control->killwait(child) != Processctl->Retired) {
        raise "group process identity differed after activation";
    }
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    if (result == nil || sys->fprint(result, "shared buffered group\n") != 22)
        raise "cannot report activated resident group";
}

# EN: Keep the slice alias until the transfer and report this owner's PID before and after the cut.
# RU: Удержать срез до переноса и сообщить PID владельца до и после остановки.
producer(control: Processctl, queue, identity: chan of int, window: array of byte)
{
    identity <-= control->pid();
    offset := 0;
    for (i := 0; i < 250000; i++)
        offset = (offset + 7) % 273;
    prior := int window[1];
    window[1] = byte 42;
    queue <-= prior + offset;
    identity <-= control->pid();
    <-identity;
}
