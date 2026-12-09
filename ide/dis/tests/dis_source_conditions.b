# Copyright (c) 2026 bhgv
# EN: Exercise the production debugger session before the root begins executing.
# RU: Проверить штатный отладочный сеанс до исполнения корневого модуля.
implement Check;
include "sys.m";
include "idedebug.m";

Check: module {init: fn();}; # Mounted test executable.
sys: Sys; # Fixture's workspace and inherited channels.
owner: chan of Idedebug->Request; # Real debugger session owner.
replies: chan of Idedebug->Reply; # One acknowledgement per command.


# EN: Fail the fixture with the first observed mismatch.
# RU: Завершить пример с первым обнаруженным расхождением.
require(ok: int, message: string)
{
    if (!ok) {
        sys->print("FAIL %s\n", message);
        raise "fail: Dis source and conditions";
    }
}


# EN: Exchange a request over the same typed API used by the desktop.
# RU: Передать запрос через тот же типизированный API, что и у рабочего стола.
send(operation: int, target: ref Idedebug->Target, point: string): Idedebug->Reply
{
    owner <-= Idedebug->Request(1, 1, operation, target, point, nil, replies);
    return <-replies;
}


# EN: Test whether a copied delimiter-framed field equals the expected token.
# RU: Проверить точное совпадение поля, прочитанного из строки с разделителями.
contains(text, separators, token: string): int
{
    (nil, values) := sys->tokenize(text, separators);
    for (; values != nil; values = tl values) {
        if (hd values == token) {
            return 1;
        }
    }
    return 0;
}


# EN: Observe a retained stop with a real change notification and a fresh copied snapshot.
# RU: Увидеть подтверждённую остановку через уведомление и свежий снимок.
awaitstop(answer: Idedebug->Reply, events: ref Sys->FD): Idedebug->Reply
{
    bytes := array[256] of byte;
    lastcatalog := answer.catalog;
    for (i := 0; i < 16 && answer.watch == nil; ++i) {
        require(sys->read(events, bytes, len bytes) > 0, "missing Dis debugger event");
        answer = send(Idedebug->Snapshot, nil, nil);
        if (answer.catalog != nil) {
            lastcatalog = answer.catalog;
        }
    }
    require(answer.watch != nil, "missing Dis breakpoint stop: " + answer.source);
    answer.catalog = lastcatalog;
    return answer;
}


# EN: Set a point before a dynamically loaded module executes and check native short-circuiting.
# RU: Поставить точку до исполнения динамически загружаемого модуля и проверить короткое вычисление.
checkmodule(attach: Idedebug->Reply, events: ref Sys->FD)
{
    require(contains(attach.catalog, "\n", "2f656e7472792e62") &&
        contains(attach.catalog, "\n", "2f6368696c642e62"), "catalog omitted root or unloaded module: " + attach.catalog);
    answer := send(Idedebug->Break, nil, "if 6 /child.b\tmissing == 9");
    require(answer.status == Idedebug->Refused && answer.points == nil && answer.diagnostic != nil,
        "an unknown name installed a point: " + answer.source);
    answer = send(Idedebug->Break, nil, "if 6 /child.b\tcount == 0 ||");
    require(answer.status == Idedebug->Refused && answer.points == nil, "malformed condition installed a point");
    condition := "count >= 3 && !(count > 4) && values != nil && state.amount == 7 && (values[1] == 42 && scale < -1.25 || values[99] == 2)";
    answer = send(Idedebug->Break, nil, "if 6 /child.b\t" + condition);
    require(answer.status == Idedebug->Ok && answer.diagnostic == nil && answer.points != nil,
        "install guarded deferred point: " + answer.source);
    answer = awaitstop(send(Idedebug->Continue, nil, nil), events);
    require(contains(answer.watch.symbols, " ", "2f6368696c642e62") &&
        contains(answer.watch.rows, " ;", "307833") && contains(answer.watch.rows, " ;", "30783261") &&
        !contains(answer.source, "\n",
        "Breakpoint stopped because a condition operand is unavailable at this instruction."),
        "guard stopped at the wrong count or touched a short-circuited operand: " + answer.source + " " + answer.watch.rows);
    edit := answer.watch.stop + " 0 7374617465/6c6162656c 73616c706861 73d0bfd180d0b8d0b2d0b5d182";
    answer = send(Idedebug->WatchEdit, nil, edit);
    require(answer.status == Idedebug->Ok && contains(answer.watch.rows, " ;", "d0bfd180d0b8d0b2d0b5d182"),
        "UTF-8 ADT Watch edit: " + answer.source + " " + answer.diagnostic);
    answer = send(Idedebug->WatchEdit, nil, edit);
    require(answer.status == Idedebug->Refused, "outdated string edit was accepted");
    answer = send(Idedebug->Break, nil, "if 6 /child.b\tvalues[99] == 0");
    require(answer.status == Idedebug->Ok, "replace a valid guard with a runtime-unavailable operand");
    answer = awaitstop(send(Idedebug->Continue, nil, nil), events);
    require(contains(answer.source, "\n", "Breakpoint stopped because a condition operand is unavailable at this instruction."),
        "unavailable operand did not yield an explicit frozen stop: " + answer.source);
    answer = send(Idedebug->Break, nil, "if 6 /child.b\t$return == 22 && state.amount == 7");
    require(answer.status == Idedebug->Ok, "install the comparison at the completed return: " + answer.diagnostic);
    answer = awaitstop(send(Idedebug->Continue, nil, nil), events);
    require(contains(answer.watch.rows, " ;", "307837") &&
        !contains(answer.source, "\n", "Breakpoint stopped because a condition operand is unavailable at this instruction."),
        "return-value predicate stopped at the wrong call: " + answer.source);
    answer = send(Idedebug->Clear, nil, "line 6 /child.b");
    require(answer.status == Idedebug->Ok && answer.points == nil, "clear conditional marker and native point");
    sys->print("PASS Dis deferred conditions, ADT fields, return values and UTF-8 Watch editing\n");
}


# EN: Resolve a breakpoint in a .bs whose symbols came only from the compiled image.
# RU: Разрешить точку в .bs, получив символы только из скомпилированного образа.
checkscript(events: ref Sys->FD)
{
    answer := send(Idedebug->Break, nil, "line 12 /driver.b");
    require(answer.status == Idedebug->Ok, "driver breakpoint before the script call: " + answer.source);
    answer = awaitstop(send(Idedebug->Continue, nil, nil), events);
    require(contains(answer.catalog, "\n", "2f656e7472792e6273"), "embedded script catalog: " + answer.catalog);
    answer = send(Idedebug->Break, nil, "if 6 /entry.bs\tindex == 3");
    require(answer.status == Idedebug->Ok, "embedded map breakpoint: " + answer.source);
    answer = awaitstop(send(Idedebug->Continue, nil, nil), events);
    require(contains(answer.watch.symbols, " ", "2f656e7472792e6273") && contains(answer.watch.rows, " ;", "307833"),
        "embedded map did not stop on the expected script value: " + answer.source);
    sys->print("PASS Dis embedded script catalog and condition\n");
}


# EN: Attach at instruction zero and dispatch one of the source map scenarios.
# RU: Подключиться на нулевой инструкции и выполнить сценарий для выбранного типа карты.
init()
{
    sys = load Sys Sys->PATH;
    debug := load Idedebug Idedebug->PATH;
    Target: import debug;
    owner = debug->start(1);
    replies = chan of Idedebug->Reply;
    events := sys->open("/.fd/10", Sys->OREAD);
    target := ref Target.Dis(sys->open("/.fd/8", Sys->OWRITE), sys->open("/.fd/9", Sys->OREAD), 0, events, "", nil);
    answer := send(Idedebug->Attach, target, nil);
    answer = awaitstop(answer, events);
    (n, fields) := sys->tokenize(answer.watch.stop, ":");
    require(answer.attached && answer.status == Idedebug->Ok && n == 3 && hd tl tl fields == "0",
        "target ran before entry attach: " + answer.source);
    if (sys->open("/entry.bs", Sys->OREAD) != nil) {
        checkscript(events);
    } else {
        checkmodule(answer, events);
    }
    send(Idedebug->Shutdown, nil, nil);
}
