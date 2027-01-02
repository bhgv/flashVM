# Copyright (c) 2026 bhgv
# EN: Compile native SWF 9 and check its source stops through the paired IDE owner.
# RU: Собрать нативный SWF 9 и проверить остановки через владельца отладки IDE.
implement AttachedAs3;
include "sys.m";
include "fircompiler.m";
include "idedebug.m";
include "idefileops.m";

AttachedAs3: module {init: fn();};
sys: Sys;
owner: chan of Idedebug->Request;
replies: chan of Idedebug->Reply;


# EN: Stop the test with an exact failed observation.
# RU: Остановить тест с точным сообщением о неудачной проверке.
require(ok: int, problem: string)
{
    if (!ok) {
        sys->print("FAIL %s\n", problem);
        raise "fail: attached AS3";
    }
}


# EN: Test whether a copied diagnostic or state contains the exact marker.
# RU: Найти точную метку в копии диагностики или состояния.
contains(text, marker: string): int
{
    for (at := 0; at + len marker <= len text; ++at) {
        if (text[at:at+len marker] == marker) {
            return 1;
        }
    }
    return 0;
}


# EN: Export a paired image and sidecar from the native compiler and VFS entry.
# RU: Выгрузить фильм и файл исходников нативного компилятора с входом из VFS.
build(files: Idefileops)
{
    tools := load Fircompiler Fircompiler->PATH;
    require(tools != nil, "native AS3 compiler unavailable");
    (status, entry) := files->readbytes(sys, "Project.as3", Fircompiler->MaxSource);
    require(status == Idefileops->Ok, "read entry");
    (imported, price) := files->readbytes(sys, "project/price.as3", Fircompiler->MaxSource);
    require(imported == Idefileops->Ok, "read imported source");
    inputs := array[] of {("/project/price.as3", price)};
    (stage, movie, sources, problem, nil, nil, nil, nil, nil, nil) :=
        tools->compileproject(0, 1, entry, "/Project.as3", inputs);
    require(stage == Fircompiler->Ok, problem);
    require(files->writebytes(sys, "Project.swf", movie, 1) == Idefileops->Ok, "export movie");
    require(files->writebytes(sys, "Project.sources", sources, 1) == Idefileops->Ok, "export source index");
}


# EN: Upload a standalone movie, keeping its source catalog on the player side.
# RU: Загрузить фильм, оставив указатель исходников на стороне плеера.
upload(files: Idefileops)
{
    (status, movie) := files->readbytes(sys, "Project.swf", 8192);
    require(status == Idefileops->Ok && len movie > 8, "read fixture movie");
    value := array[len movie + 4] of byte;
    value[0] = byte (len movie >> 24);
    value[1] = byte (len movie >> 16);
    value[2] = byte (len movie >> 8);
    value[3] = byte len movie;
    value[4:] = movie;
    fd := sys->open("/rpc/.upload", Sys->OWRITE);
    require(fd != nil && sys->write(fd, value, len value) == len value, "upload native movie");
}


# EN: Send a command to the same typed session owner used by the desktop.
# RU: Послать команду штатному типизированному владельцу сеанса IDE.
send(op: int, target: ref Idedebug->Target, point: string): Idedebug->Reply
{
    owner <-= Idedebug->Request(1, 1, op, target, point, nil, replies);
    return <-replies;
}


# EN: Wait for an acknowledged stop without assuming a playback tick duration.
# RU: Дождаться подтверждённой остановки без предположений о длительности такта.
stopped(result: Idedebug->Reply, previous: string): Idedebug->Reply
{
    notices := array[256] of byte;
    events := result.events;
    while (result.status == Idedebug->Ok &&
        (result.watch == nil || result.watch.stop == previous)) {
        require(events != nil && sys->read(events, notices, len notices) > 0, "missing debugger event");
        result = send(Idedebug->Poll, nil, "");
    }
    require(result.status == Idedebug->Ok && result.watch != nil, "no source stop: " + result.source);
    return result;
}


# EN: Read the copied dependency bytes using the range returned to the IDE.
# RU: Прочитать снимок зависимости по диапазону, переданному IDE.
checkcatalog(catalog: string)
{
    (nil, rows) := sys->tokenize(catalog, "\n");
    require(rows != nil, "source catalog missing");
    for (rows = tl rows; rows != nil; rows = tl rows) {
        (count, fields) := sys->tokenize(hd rows, " ");
        if (count == 3 && hd fields == "2f70726f6a6563742f70726963652e617333") {
            offset := int hd tl fields;
            size := int hd tl tl fields;
            fd := sys->open("/rpc/.debug-sources", Sys->OREAD);
            require(fd != nil && size > 0 && size < 1024, "read source range");
            bytes := array[size] of byte;
            require(sys->seek(fd, big offset, Sys->SEEKSTART) == big offset &&
                sys->readn(fd, bytes, size) == size && contains(string bytes, "var total:Number = value + 8;"),
                "source range did not contain the compiled dependency");
            return;
        }
    }
    require(0, "linked source missing from catalog");
}


# EN: Stop in the constructor, enter its linked call and inspect the actual frame.
# RU: Остановиться в конструкторе, войти во включённый вызов и прочитать его кадр.
init()
{
    sys = load Sys Sys->PATH;
    files := load Idefileops Idefileops->PATH;
    require(files != nil, "file service unavailable");
    if (sys->open("/rpc/.state", Sys->OREAD) == nil) {
        build(files);
        return;
    }
    debug := load Idedebug Idedebug->PATH;
    require(debug != nil, "debugger unavailable");
    Target: import debug;
    upload(files);
    owner = debug->start(1);
    replies = chan of Idedebug->Reply;
    answer := send(Idedebug->Attach, ref Target.Flash("/rpc/.state"), "");
    require(answer.attached && answer.status == Idedebug->Ok, "attach: " + answer.source);
    checkcatalog(answer.catalog);
    answer = send(Idedebug->Break, nil, "line 6 /Project.as3");
    require(answer.status == Idedebug->Ok, "constructor point: " + answer.source);
    require(contains(answer.points, "6 0 2f50726f6a6563742e617333"), "entry path in point snapshot");
    answer = stopped(send(Idedebug->Continue, nil, ""), "");
    require(contains(answer.source, "/Project.as3:6"), "constructor source: " + answer.source);
    answer = send(Idedebug->Clear, nil, "line 6 /Project.as3");
    require(answer.status == Idedebug->Ok, "clear constructor point");
    previous := answer.watch.stop;
    answer = stopped(send(Idedebug->Step, nil, ""), previous);
    require(contains(answer.source, "/project/price.as3:3") && contains(answer.data, "value number 2") &&
        contains(answer.stack, "\n1="), "linked stop: " + answer.source + "\n" + answer.data + answer.stack);
    answer = send(Idedebug->Continue, nil, "");
    require(answer.status == Idedebug->Ok, "resume linked call");
    send(Idedebug->Shutdown, nil, "");
    sys->print("PASS attached SWF 9 catalog, constructor point and linked source step with frame locals\n");
}
