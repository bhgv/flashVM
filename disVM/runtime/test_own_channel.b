# Copyright (c) 2026 bhgv
# EN: Exercise typed, managed channel payloads through native Dis processes.
# RU: Проверить типизированные управляемые сообщения между процессами Dis.
implement OwnChannel;
include "sys.m";
include "test_own_channel_worker.b";

OwnChannel: module { init: fn(); }; # Native interpreter and JIT entry.
broker: chan of ref ChannelMessage; # Shared module cell held by the loader's GC map.


# EN: Verify lexical declarations, shared globals and buffered/rendezvous messages.
# RU: Проверить локальные объявления, общую переменную и оба режима каналов.
init()
{
    sys := load Sys Sys->PATH;
    reply: ref ChannelMessage;
    if (reply != nil || broker != nil) {
        raise "uninitialized reference";
    }
    broker = chan of ref ChannelMessage;
    messages := chan[1] of ChannelMessage;
    spawn issue(messages);
    reply = <-broker;
    value := <-messages;
    if (reply.text != "Москва" || reply.count + value.count != 42 || value.text != reply.text) {
        raise "incorrect typed channel transfer";
    }
    sys->print("Coco/R channels OK\n");
}
