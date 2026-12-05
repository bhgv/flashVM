# Copyright (c) 2026 bhgv
# EN: Keep a provider-owned returned channel alive while moving its consumer.
# RU: Сохранить возвращённый провайдером канал, пока его потребитель переносится.
implement ProxyMove;
include "sys.m";
include "chain-channel-lifetime.m";

ProxyMove: module { init: fn(); };


# EN: Obtain two aliases for the same provider-owned channel. The call frame retires.
# RU: Получить два алиаса одного канала провайдера. Кадр вызова освобождается.
openchannel(sys: Sys): (chan of int, chan of int)
{
    api := load Chainchannellifetime "/transport/mounted/channel-lifetime.dis";
    if (api == nil) {
        raise sys->sprint("load channel provider: %r");
    }
    return api->buffered(42);
}


# EN: Exchange through the same provider buffer on both sides of the migration.
# RU: Обменяться через один буфер провайдера по обе стороны переноса.
init()
{
    sys := load Sys Sys->PATH;
    (first, alias) := openchannel(sys);
    if (first == nil || first != alias) {
        raise "returned channel alias differs";
    }
    sys->print("remote channel ready\n");
    while (sys->open("/proceed", Sys->OREAD) == nil) {
        sys->sleep(20);
    }
    if (first != alias || <-alias != 42) {
        raise "provider buffer changed during transfer";
    }
    first <-= 73;
    alt {
        value := <-alias =>
            if (value != 73) {
                raise "returned channel reply differs";
            }
        * =>
            raise "returned channel lost its buffered record";
    }
    output := sys->open("/provider-result.txt", Sys->OWRITE);
    line := "same provider channel\n";
    if (output == nil || sys->fprint(output, "%s", line) != len line) {
        raise "cannot report exact remote channel";
    }
}
