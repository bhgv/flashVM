# Copyright (c) 2026 bhgv
# EN: Use the same native Limbo contract with the stock movie and the independent C provider.
# RU: Проверка одного контракта Limbo со штатным фильмом и независимым провайдером C.
implement Client;
include "sys.m";
include "styxnamed.m";

Client: module { init: fn(); };
Results: module {
    Box: adt { value: int; }; # Copied position changed and returned through its original identity.
    compose: fn(box: ref Box, option: int, absent: string): (ref Box, array of chan of int, chan of string);
    buffered: fn(seed: string): chan of string;
    meeting: fn(seed: int): chan of int;
    retired: fn(ignored: int): int;
};
Graphchannel: module {
    Box: adt { value: int; }; # One object can occupy both positions in the portable tuple.
    Payload: type (ref Box, ref Box); # Aliases are scoped to the element's graph.
    graphport: fn(seed: int): chan of Payload;
};
Carrier: module {
    retained: fn(seed: string): chan of array of byte;
    retired: fn(check: int): int;
};
Livechannel: module {
    Box: adt { value: int; }; # Original state keeps its identity after receiving.
    liveport: fn(seed: int): chan of ref Box;
    retired: fn(check: int): int;
};
sys: Sys; # Borrowed system interface for fixture setup and polling.
named: Styxnamed; # Registry and carrier inspection for the FlashVM path.
Table: import named;

include "named_movie_upload.b";


# EN: Verify transactional copy-back and distinct leased keys, including an all-nil result.
# RU: Сверить обратную запись и раздельные ключи аренд, включая результат только с nil.
compound(service: Results)
{
    box := ref Results->Box(12);
    (same, ports, text) := service->compose(box, 0, nil);
    if (box.value != 17 || same == nil || ports == nil || len ports != 3 ||
        ports[0] == nil || ports[0] != ports[1] || ports[2] != nil || text == nil) {
        raise "incorrect graph updates or channel aliases";
    }
    same.value = 41;
    if (box.value != 41 || <-ports[0] != 71 || <-text != "label") {
        raise "result did not reuse the original ref and its typed channel keys";
    }
    ports[1] <-= 72;
    if (<-ports[0] != 72) {
        raise "aliased result channels do not share their queue";
    }
    refused := 0;
    {
        (ignored, other, unused) := service->compose(box, 1, nil);
        if (ignored != nil || other != nil || unused != nil) {
            raise "unexpected valid bad result";
        }
    } exception {
    "unexpected valid bad result" =>
        raise "invalid composite result succeeded";
    * =>
        refused = 1;
    }
    if (!refused || box.value != 41) {
        raise "failed composite reply applied a ref update";
    }
    (same, ports, text) = service->compose(box, 2, nil);
    if (box.value != 46 || same != box || text != nil || ports == nil ||
        len ports != 1 || ports[0] != nil) {
        raise "all-nil channel result did not preserve the value fields";
    }
}


# EN: Confirm independent direction queues and select both sides of a rendezvous.
# RU: Проверить раздельные направления очереди и обе стороны rendezvous.
exchange(service: Results)
{
    fifo := service->buffered("hello");
    if (fifo == nil || <-fifo != "hello") {
        raise "buffered endpoint did not publish its seed";
    }
    fifo <-= "from-dis";
    if (<-fifo != "echo:from-dis") {
        raise "peer received its own send or the owner failed to reply";
    }
    fifo = nil;

    sync := service->meeting(5);
    if (sync == nil) {
        raise "rendezvous endpoint did not publish";
    }
    idle := chan of int;
    alt {
    sync <-= 42 =>
        ;
    wrong := <-idle =>
        raise sys->sprint("unexpected receive branch %d", wrong);
    }
    alt {
    answer := <-sync =>
        if (answer != 47) {
            raise "the owner lost the rendezvous value";
        }
    idle <-= -1 =>
        raise "unexpected send branch";
    }
    sync = nil;
    for (i := 0; i < 200; ++i) {
        if (service->retired(0) == 1) {
            return;
        }
        sys->sleep(10);
    }
    raise "closing the result did not retire its owner endpoint";
}


# EN: Read the outstanding one-shot transfers from a running registry.
# RU: Прочитать число ожидающих передач в работающем реестре.
tickets(): int
{
    (count, fields) := sys->tokenize(named->stats(), " \n");
    key := "carrier_tickets=";
    for (; fields != nil; fields = tl fields) {
        field := hd fields;
        if (len field > len key && field[0:len key] == key) {
            return int field[len key:];
        }
    }
    raise "registry report has no carrier count";
}


# EN: Wait until the peer releases the exact result and the registry reaches target.
# RU: Дождаться отзыва точного результата и нужного числа передач в реестре.
retired_carrier(service: Carrier, target: int)
{
    for (i := 0; i < 200; ++i) {
        if (service->retired(1) == 0 && tickets() == target) {
            return;
        }
        sys->sleep(10);
    }
    raise "result channel did not retire its unread tickets";
}


# EN: Drop one unread result and keep a second ticket already taken by the peer.
# RU: Отбросить непрочитанный результат и сохранить второй жетон, уже принятый получателем.
carriers()
{
    named = load Styxnamed Styxnamed->PATH;
    named->init();
    service := load Carrier "/peer/mounted/channel-results.dis";
    if (service == nil) {
        raise sys->sprint("cannot load byte result producer: %r");
    }
    abandoned := service->retained("unread");
    if (abandoned == nil || tickets() != 1) {
        raise "the unread result did not reserve its ticket";
    }
    abandoned = nil;
    retired_carrier(service, 0);
    forwarded := service->retained("forwarded");
    frame := <-forwarded;
    forwarded = nil;
    retired_carrier(service, 1);
    RecordMessage, Table: import named;
    pick value := named->unpack(frame) {
    Reference =>
        if (value.target.asstring() != "forwarded" || tickets() != 0) {
            raise "retirement discarded an already forwarded ticket";
        }
        value.target.close();
    * =>
        raise "retirement lost the already forwarded reference";
    }
}


# EN: Verify both directions through the independent C provider's typed result.
# RU: Проверить оба направления через типизированный результат независимого провайдера C.
graph_exchange()
{
    service := load Graphchannel "/peer/mounted/channel-results.dis";
    if (service == nil) {
        raise sys->sprint("graph channel module did not load: %r");
    }
    wire := service->graphport(0);
    if (wire == nil) {
        raise "graph channel was not published";
    }
    input := ref Graphchannel->Box(37);
    wire <-= (input, input);
    (first, second) := <-wire;
    if (first == nil || first != second || first.value != 37) {
        raise "C graph channel lost the alias";
    }
    first.value = 91;
    if (second.value != 91 || input.value != 91) {
        raise "C graph channel violated graph ownership";
    }
}

# EN: Retain providers' original objects beyond the lifetime of the channel wrapper.
# RU: Удержать оригиналы провайдера после освобождения оболочки канала.
live_exchange()
{
    service := load Livechannel "/peer/mounted/channel-results.dis";
    for (i := -1; i <= 1; i += 2) {
        seed := 25 * i;
        wire := service->liveport(seed);
        if (wire == nil) {
            raise "provider could not publish a live result";
        }
        item := <-wire;
        wire = nil;
        if (item == nil || item.value != seed) {
            raise "provider did not send its original value";
        }
        item.value += 13;
        if (service->retired(2) != seed + 13) {
            raise "live result did not update the provider's original";
        }
        item = nil;
    }
}


# EN: Load the proper provider through the ordinary mounted Dis interface.
# RU: Загрузить подходящий провайдер через штатный смонтированный интерфейс Dis.
init()
{
    sys = load Sys Sys->PATH;
    (movie, nil) := sys->stat("result-channels.swf");
    if (movie == 0) {
        start("result-channels.swf");
    }
    service: Results;
    for (i := 0; i < 200 && service == nil; ++i) {
        service = load Results "/peer/mounted/channel-results.dis";
        if (service == nil) {
            sys->sleep(10);
        }
    }
    if (service == nil) {
        raise sys->sprint("result-channel module did not load: %r");
    }
    compound(service);
    exchange(service);
    live_exchange();
    if (movie == 0) {
        carriers();
    } else {
        graph_exchange();
    }
    sys->print("PASS native result-channels RPC paired VMs\n");
}
