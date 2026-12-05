# Copyright (c) 2026 bhgv
# EN: Resume blocked local receive, send and ALT instructions in a transferred job.
# RU: Возобновить заблокированные recv, send и ALT при переносе локальной задачи.
implement Channelwait;
include "sys.m";

Channelwait: module { init: fn(); };


# EN: Poll a test-controlled file in the current VFS. The caller keeps its place across transfer.
# RU: Проверять управляющий файл в текущей VFS. Вызывающий сохраняет своё место при переносе.
awaitfile(sys: Sys, name: string)
{
    while (sys->open(name, Sys->OREAD) == nil) {
        delay := 0;
        for (i := 0; i < 1000; i++) {
            delay += i;
        }
        if (delay != 499500) {
            raise "invalid test delay";
        }
    }
}


# EN: Wait for an ordinary receive and keep the result until the owner reads it.
# RU: Дождаться обычного recv и удерживать результат до чтения владельцем.
receive(input, report: chan of int)
{
    value := <-input;
    report <-= value;
}


# EN: Wait for a selected input guard. A decoy distinguishes the actual branch.
# RU: Дождаться готовой входной ветки. Запасной канал отличает выбранную ветку.
selectrecv(decoy, input, report: chan of int)
{
    value := 0;
    alt {
        value = <-decoy => value = -1;
        value = <-input => value += 4;
    }
    report <-= value;
}


# EN: Exercise an already queued send alongside the two independent receives.
# RU: Проверить уже поставленный в очередь send вместе с двумя отдельными recv.
send(value: int, output: chan of int)
{
    output <-= value;
}


# EN: Start an earlier resident that joins the same queue only after the later resident.
# RU: Запустить раннего резидента, который встанет в ту же очередь после позднего.
sendlater(sys: Sys, output: chan of int)
{
    awaitfile(sys, "/second");
    output <-= 71;
}


# EN: Start five residents and check exact delivery, including the pending send order.
# RU: Запустить пять резидентов и проверить доставку, в том числе порядок ожидающих send.
init()
{
    sys := load Sys Sys->PATH;
    first, decoy, alternative, report, pending: chan of int;
    first = chan of int;
    decoy = chan of int;
    alternative = chan of int;
    report = chan of int;
    pending = chan of int;
    spawn receive(first, report);
    spawn selectrecv(decoy, alternative, report);
    spawn sendlater(sys, pending);
    spawn send(63, pending);
    sys->print("waiting job started\n");
    awaitfile(sys, "/deliver");
    first <-= 7;
    alternative <-= 11;
    awaitfile(sys, "/finish");
    a := <-report;
    b := <-report;
    c := <-pending;
    d := <-pending;
    if (!((a == 7 && b == 15) || (a == 15 && b == 7)) || c != 63 || d != 71) {
        raise "a channel transfer was lost or repeated";
    }
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    if (result == nil || sys->fprint(result, "exact local waits\n") != 18) {
        raise "cannot report resumed channel waits";
    }
}
