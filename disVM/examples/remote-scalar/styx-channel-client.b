# Copyright (c) 2026 bhgv
# EN: Load a remote library normally and pass live local Limbo channels.
# RU: Загрузить удалённую библиотеку обычным load и передать живые каналы Limbo.
implement Channelclient;
include "sys.m";
include "processctl.m";
include "chain-channel.m";

Channelclient: module { init: fn(); };


# EN: Advertise a channel inside its first message and verify identity across both directions.
# RU: Выдать канал внутри первого сообщения и проверить идентичность в обоих направлениях.
check_nested(remote: Chainchannel)
{
    input := chan[2] of Chainchannel->Relayed;
    output := chan[1] of Chainchannel->Relayed;
    known := chan of int;
    fresh := chan[1] of int;
    input <-= ("new", array[] of {fresh, nil, known}, known);
    input <-= ("alias", array[] of {fresh, fresh}, fresh);
    if (remote->nested(input, output, known) != fresh) {
        raise "nested channel was not returned as its original";
    }
    (text, ports, left) := <-output;
    if (text != "back" || len ports != 3 || ports[0] != fresh || ports[1] != nil ||
        ports[2] != known || left != fresh || <-fresh != 44) {
        raise "nested channel was not delivered with its original queue";
    }
    fresh <-= 65;
    (slot, value, chosen) := remote->choose(array[] of {nil, known, fresh, fresh});
    if ((slot != 2 && slot != 3) || value != 65 || len chosen != 4 || chosen[0] != nil ||
        chosen[1] != known || chosen[2] != fresh || chosen[3] != fresh) {
        raise "channel array changed its member index or identity";
    }
}


# EN: Pass an aggregate exceeding a single Styx message and validate the reconstructed result.
# RU: Передать составное значение больше сообщения Styx и проверить восстановленный итог.
check_typed(remote: Chainchannel)
{
    Item: import remote;
    input := chan[1] of Chainchannel->Payload;
    output := chan[1] of Chainchannel->Payload;
    wide := chan of big;
    tiny := chan[1] of byte;
    fraction := chan[1] of real;
    text := chan[1] of string;
    data := array[900] of int;
    for (i := 0; i < len data; i++) {
        data[i] = i*2;
    }
    item := ref Item(37);
    input <-= ("Юнибас", data, item, item);
    tiny <-= byte 251;
    fraction <-= 1.25;
    text <-= nil;
    next := chan of int;
    spawn typed_wide(output, wide, next, item);
    if (remote->typed(input, output, wide) != 1 || <-next != 1 ||
        data[899] != 1798 || item.number != 91 ||
        remote->scalars(tiny, fraction, text) != 1 || <-text != "✓") {
        raise "typed remote channels failed";
    }
}


# EN: Mutate the caller's object after delivery, then check that forwarding restores its identity.
# RU: Изменить объект владельца после передачи и проверить возврат точной ссылки.
typed_wide(output: chan of Chainchannel->Payload, wide: chan of big, done: chan of int,
    item: ref Chainchannel->Item)
{
    if (<-wide != big 1) {
        raise "live field exchange did not begin";
    }
    item.number = 43;
    wide <-= big 2;
    (text, data, first, second) := <-output;
    wide <-= big 9223372036854775807;
    done <-= text == "✓" && len data == 900 && data[899] == -18 &&
        first == item && second == item && item.number == 91;
}


# EN: Increment the same remote field from a second resident to exercise atomic updates.
# RU: Прибавлять к одному удалённому полю из второго процесса для проверки атомарности.
bump_live(item: ref Chainchannel->Liveitem, done: chan of int)
{
    for (i := 0; i < 12; i++) {
        item.number++;
    }
    done <-= 1;
}


# EN: Retain only the reference after the last channel descriptor retires.
# RU: Оставить только ссылку после освобождения последнего дескриптора канала.
check_live_result(remote: Chainchannel)
{
    (data, report) := remote->livechannel(0);
    item := <-data;
    if (item.number != 61 || item.wide != big 9007199254740993 ||
        item.fraction != 1.25 || item.small != byte 238 || item.text != "owner" ||
        len item.values != 3 || len item.queue != 2) {
        raise "provider reference has wrong initial fields";
    }
    child := item.child;
    childagain := item.child;
    previous := item.values;
    if (child == nil || child != childagain || child.number != 41 || previous[2] != 7) {
        raise "compound reference lost its typed field or child identity";
    }
    child.number += 12;
    item.child = child;
    previous[1:] = previous[0:2];
    if (previous[0] != 3 || previous[1] != 3 || previous[2] != 5) {
        raise "overlapping live slice assignment did not snapshot its source";
    }
    previous[1:] = array[] of {5, 7};
    window := previous[1:3];
    window[1] = 31;
    copied := previous[-2:];
    copied[1] = 33;
    if (previous[2] != 31 || copied[1] != 33) {
        raise "array slice lost its alias or explicit copy";
    }
    if (item.values[2] != 31 || item.values != previous) {
        raise "assigned array lost its live identity";
    }
    item.values = window;
    values := item.values;
    values[1] = 17;
    if (item.values[1] != 17 || previous[2] != 31) {
        raise "indexed update missed the original array";
    }
    item.queue = 19 :: nil;
    if (hd item.queue != 19 || len tl item.queue != 0) {
        raise "direct access to a list field failed";
    }
    item.number += 10;
    item.wide += big 1;
    item.fraction = 2.5;
    item.small = byte 239;
    item.text = "Юнибас ✓";
    report <-= 1;
    local := ref Chainchannel->Liveitem(40, big 0, 0.0, byte 0, nil, nil, nil, nil);
    data <-= local;
    if (<-report != 1) {
        raise "provider did not observe its field writes";
    }
    back := <-data;
    if (back != local || local.number != 49) {
        raise "reverse field grant did not update and restore the caller's original";
    }
    data = nil;
    report = nil;
    sys := load Sys Sys->PATH;
    sys->sleep(80);
    if (item.number != 81 || item.text != nil || child.number != 55) {
        raise "live field lost its lease after the channels were released";
    }
    item.number = 82;
    item.text = "late";
    observed := item.text;
    if (item.number != 82 || observed != "late") {
        raise "exported field could not be changed under the retained reference";
    }
    done := chan of int;
    spawn bump_live(item, done);
    spawn bump_live(item, done);
    if (<-done + <-done != 2 || item.number != 106) {
        raise "concurrent live field increments lost an update";
    }
    replacement := ref Chainchannel->Item(97);
    item.child = replacement;
    if (item.child == nil || item.child != replacement || item.child.number != 97 || child.number != 55) {
        raise "child replacement lost its original identity";
    }
    item = nil;
}


# EN: Check provider aliases and return the issued object on the original channel.
# RU: Проверить алиасы провайдера и вернуть объект по прежнему каналу.
fresh_reference(input, output: chan of ref Chainchannel->Item, result: chan of ref Chainchannel->Item)
{
    first := <-output;
    second := <-output;
    if (first == nil || first != second || first.number != 11) {
        raise "fresh provider object lost identity between messages";
    }
    first.number = 47;
    input <-= first;
    result <-= first;
}


# EN: Use a provider's field grant after the borrowed channels and call have ended.
# RU: Использовать поля объекта провайдера после закрытия заимствованных каналов.
check_fresh(remote: Chainchannel)
{
    input := chan of ref Chainchannel->Item;
    output := chan of ref Chainchannel->Item;
    result := chan[1] of ref Chainchannel->Item;
    spawn fresh_reference(input, output, result);
    if (remote->shareref(input, output) != 1) {
        raise "fresh reference did not return to the provider's original";
    }
    item := <-result;
    input = output = nil;
    if (item.number != 49) {
        raise "provider reference was released with the borrowed call";
    }
    item.number = 67;
    if (item.number != 67) {
        raise "provider reference stopped accepting writes after the call";
    }
}


# EN: Cover shared publication growth and accesses after the original fid closes.
# RU: Проверить рост общей публикации и доступ после закрытия исходного fid.
check_retained(remote: Chainchannel)
{
    data := array[24] of ref Chainchannel->Item;
    for (i := 0; i < len data; i++) {
        data[i] = ref Chainchannel->Item(i);
    }
    input := chan[1] of array of ref Chainchannel->Item;
    input <-= data;
    if (remote->saveitems(input) != len data) {
        raise "retained field service did not admit all objects";
    }
    input = nil;
    sys := load Sys Sys->PATH;
    sys->sleep(80);
    if (remote->updateitems(32) != len data) {
        raise "saved references ended with the original call";
    }
    for (j := 0; j < len data; j++) {
        if (data[j].number != j + 32) {
            raise "later invocation failed to update a retained original";
        }
    }
}


# EN: Exchange values through an ordinary local alt and report the observed result.
# RU: Обменяться значениями через обычный локальный alt и сообщить принятый результат.
local_peer(input, output, done: chan of int)
{
    alt {
        input <-= 42 =>
            done <-= <-output;
    }
}


# EN: Publish this worker's PID, then let its owner cancel the waiting call.
# RU: Сообщить PID исполнителя, затем дать владельцу отменить ожидающий вызов.
will_cancel(remote: Chainchannel, control: Processctl, parked, started, done: chan of int)
{
    started <-= control->pid();
    input := chan of int;
    failed := 0;
    {
        remote->exchange(2, input, (parked, input));
    } exception {
        * => failed = 1;
    }
    done <-= failed;
}


# EN: Read into a live slice, write it back to a local file and verify both owners.
# RU: Прочитать в живой срез, записать его в локальный файл и проверить обоих владельцев.
check_live_io(sys: Sys, remote: Chainchannel)
{
    (data, report) := remote->livebytes(0);
    box := <-data;
    live := box.bytes[1:4];
    input := sys->open("bytes-in", Sys->OREAD);
    output := sys->create("bytes-out", Sys->OWRITE, 8r666);
    if (input == nil || output == nil || sys->read(input, live, len live) != 3 ||
        sys->write(output, live, len live) != 3) {
        raise sys->sprint("file I/O through a live byte slice failed: %r");
    }
    output = nil;
    contents := array[3] of byte;
    output = sys->open("bytes-out", Sys->OREAD);
    if (output == nil || sys->read(output, contents, len contents) != 3 ||
        contents[0] != byte 129 || contents[1] != byte 0 || contents[2] != byte 255) {
        raise "file output missed the live bytes";
    }
    report <-= 1;
    if (<-report != 1) {
        raise "file input missed the owner's original byte array";
    }
}


# EN: Check automatic argument binding, rendezvous, buffering and cancellation.
# RU: Проверить автоматическую привязку аргументов, обмен, буферизацию и отмену.
init()
{
    sys := load Sys Sys->PATH;
    control := load Processctl Processctl->PATH;
    remote := load Chainchannel "/transport/mounted/channel.dis";
    if (remote == nil || remote->exchange(3, nil, (nil, nil)) != 1) {
        raise sys->sprint("cannot load typed channel example: %r");
    }
    input := chan of int;
    output := chan of int;
    done := chan of int;
    spawn local_peer(input, output, done);
    if (remote->exchange(0, input, (output, input)) != 25 || <-done != 59) {
        raise "remote channel rendezvous failed";
    }
    buffered := chan[1] of int;
    if (remote->exchange(1, nil, (buffered, nil)) != 23 || <-buffered != -17) {
        raise "remote channel lost the caller's buffer";
    }
    started := chan of int;
    spawn will_cancel(remote, control, buffered, started, done);
    pid := <-started;
    if (<-buffered != -23 || control->cancelwait(pid) != Processctl->Cancelled || <-done != 1) {
        raise "remote channel cancellation failed";
    }
    if (remote->exchange(1, nil, (buffered, nil)) != 23 || <-buffered != -17) {
        raise "cancelled channel blocked the next call";
    }
    buffered <-= 53;
    if (remote->exchange(4, input, (buffered, input)) != 52 ||
        remote->exchange(5, nil, (output, nil)) != 37 ||
        remote->exchange(5, nil, (buffered, nil)) != 31 || <-buffered != -29) {
        raise "remote alt chose the wrong guard";
    }
    buffered <-= 53;
    if (remote->exchange(6, input, (nil, input)) != 77 ||
        remote->exchange(7, buffered, (nil, buffered)) != 54 ||
        remote->exchange(7, input, (nil, input)) != -5) {
        raise "mixed fallback alt chose the wrong guard";
    }
    buffered <-= 61;
    if (remote->exchange(8, input, (buffered, input)) != 361 ||
        remote->exchange(9, input, (nil, input)) != 341 ||
        remote->exchange(10, input, (nil, input)) != -1923) {
        raise "remote alt array lost its member index or changed the fallback destination";
    }
    buffered <-= 17;
    if (remote->exchange(11, buffered, (nil, buffered)) != 117) {
        raise "mixed alt array missed its remote member";
    }
    check_typed(remote);
    check_live_result(remote);
    check_live_io(sys, remote);
    check_fresh(remote);
    check_retained(remote);
    check_nested(remote);
    returned := remote->channelresult(buffered, 0);
    if (returned != buffered || remote->channelresult(buffered, 1) != nil) {
        raise "returned channel lost caller identity";
    }
    returned <-= 71;
    if (<-buffered != 71) {
        raise "returned channel no longer uses the original queue";
    }
    fresh := remote->channelresult(buffered, 2);
    if (fresh == nil || fresh == buffered) {
        raise "provider-owned channel lost its independent route";
    }
    fresh <-= 83;
    if (<-fresh != 83 || remote->channelresult(buffered, 0) != buffered) {
        raise "provider channel route did not survive the call";
    }
    fresh = nil;
    sys->print("PASS automatic Limbo channels over UniBus\n");
}
