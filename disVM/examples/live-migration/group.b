# Copyright (c) 2026 bhgv
# EN: Resume two dedicated residents with a shared buffered channel and aliased array view.
# RU: Возобновить двух выделенных резидентов с общим буферизированным каналом и срезом.
implement GroupMigration;
include "sys.m";

GroupMigration: module { init: fn(); };

# EN: Preserve the queued prefix and both original stacks across the same group activation.
# RU: Сохранить очередной элемент и оба исходных стека в одном запуске группы.
init()
{
    sys := load Sys Sys->PATH;
    values := array[8] of byte;
    window := values[2:5];
    values[3] = byte 17;
    queue := chan[2] of int;
    queue <-= 9;
    spawn producer(queue, window);
    sys->print("mounted group ready\n");
    local := 1;
    for (i := 0; i < 250000; i++)
        local += 3;
    first := <-queue;
    second := <-queue;
    if (first != 9 || second != 87 || local != 750001 || values[3] != byte 42)
        raise "group data differed after activation";
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    if (result == nil || sys->fprint(result, "shared buffered group\n") != 22)
        raise "cannot report activated resident group";
}

# EN: Retain a slice alias on a second dedicated owner, then send through the reconstructed channel.
# RU: Удержать срез у второго владельца и отправить по восстановленному каналу.
producer(queue: chan of int, window: array of byte)
{
    offset := 0;
    for (i := 0; i < 250000; i++)
        offset = (offset + 7) % 273;
    prior := int window[1];
    window[1] = byte 42;
    queue <-= prior + offset;
}
