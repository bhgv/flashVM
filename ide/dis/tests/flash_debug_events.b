# Copyright (c) 2027 bhgv
# EN: Read the real player's deferred notification stream through native VFS.
# RU: Читать отложенный поток событий реального плеера через нативную VFS.
implement FlashEvents;
include "sys.m";
include "processctl.m";

FlashEvents: module {init: fn();};
sys: Sys; # Mounted fixture.
control: Processctl; # Lifecycle of the cancellable reader.


# EN: Send a complete command on an independent control fid.
# RU: Послать целую команду через независимый fid управления.
command(text: string)
{
    fd := sys->open("/screen/.state", Sys->OWRITE);
    bytes := array of byte (text + "\n");
    if (fd == nil || sys->write(fd, bytes, len bytes) != len bytes) {
        raise "fail: command " + text;
    }
}


# EN: Read one event without a timeout; publish its result to the test owner.
# RU: Читать одно событие без срока; передать результат владельцу теста.
reader(fd: ref Sys->FD, ready, result: chan of int)
{
    ready <-= control->pid();
    bytes := array[256] of byte;
    result <-= sys->read(fd, bytes, len bytes);
}


# EN: Assert that the pending reader has not completed without a publication.
# RU: Проверить, что ожидающий читатель не завершился без публикации.
quiet(result: chan of int)
{
    sys->sleep(1200);
    alt {
    value := <-result =>
        raise "fail: idle event read " + string value;
    * =>
        ;
    }
}


# EN: Check a real stop after each event (a running-state event can arrive first).
# RU: Проверить настоящую остановку после события (сначала может прийти запуск).
awaitstop(events: ref Sys->FD, bytes: array of byte): string
{
    data := array[65536] of byte;
    for (;;) {
        if (sys->read(events, bytes, len bytes) != 1) {
            raise "fail: stop notification";
        }
        state := sys->open("/screen/.state", Sys->OREAD);
        if (state == nil)
            raise "fail: state after stop notification";
        count := sys->readn(state, data, len data);
        if (count <= 0)
            raise "fail: empty state after stop notification";
        (nil, rows) := sys->tokenize(string data[:count], "\n");
        stopped := 0;
        stopid := "";
        for (; rows != nil; rows = tl rows) {
            row := hd rows;
            if (row == "debug.state=stopped")
                stopped = 1;
            if (len row > 11 && row[:11] == "debug.stop=")
                stopid = row[11:];
        }
        if (stopped && stopid != "")
            return stopid;
    }
}


# EN: Upload original compiled fixture and exercise event/command concurrency.
# RU: Загрузить собранный пример и проверить одновременные события и команды.
init()
{
    sys = load Sys Sys->PATH;
    control = load Processctl Processctl->PATH;
    events := sys->open("/screen/.debug-events", Sys->OREAD);
    bytes := array[256] of byte;
    if (events == nil || sys->read(events, bytes, len bytes) != 1) {
        raise "fail: missing initial event";
    }
    preview := sys->open("/screen/.debug-movie-events", Sys->OREAD);
    if (preview == nil || sys->read(preview, bytes, len bytes) != 1) {
        raise "fail: missing initial preview event";
    }
    previewready := chan of int;
    previewresult := chan[1] of int;
    spawn reader(preview, previewready, previewresult);
    previewpid := <-previewready;
    ready := chan of int;
    result := chan[1] of int;
    spawn reader(events, ready, result);
    pid := <-ready;
    quiet(result);
    quiet(previewresult);

    file := sys->open("/event-movie.swf", Sys->OREAD);
    upload := sys->open("/screen/.upload", Sys->OWRITE);
    data := array[65536] of byte;
    count := sys->readn(file, data[4:], len data - 4);
    data[0] = byte (count >> 24);
    data[1] = byte (count >> 16);
    data[2] = byte (count >> 8);
    data[3] = byte count;
    if (count <= 0 || upload == nil || sys->write(upload, data, count + 4) != count + 4) {
        raise "fail: upload";
    }
    if (<-result != 1) {
        raise "fail: upload event";
    }
    if (<-previewresult != 1) {
        raise "fail: upload preview event";
    }
    command("debug");
    if (sys->read(preview, bytes, len bytes) != 1) {
        raise "fail: debug preview event";
    }
    spawn reader(preview, previewready, previewresult);
    previewpid = <-previewready;
    if (sys->read(events, bytes, len bytes) != 1) {
        raise "fail: debug event";
    }
    spawn reader(events, ready, result);
    pid = <-ready;
    quiet(result);
    # A frozen target still serves a fresh state on the same connection.
    state := sys->open("/screen/.state", Sys->OREAD);
    if (state == nil || sys->read(state, data, len data) <= 0) {
        raise "fail: status while event pending";
    }
    quiet(previewresult);
    control->killwait(previewpid);
    control->killwait(pid);
    preview = sys->open("/screen/.debug-movie-events", Sys->OREAD);
    if (preview == nil || sys->read(preview, bytes, len bytes) != 1) {
        raise "fail: preview reopen after cancellation";
    }
    second := sys->open("/screen/.debug-events", Sys->OREAD);
    if (second == nil || sys->read(second, bytes, len bytes) != 1) {
        raise "fail: independent reader after cancellation";
    }
    command("arm-step");
    if (sys->read(second, bytes, len bytes) != 1)
        raise "fail: armed event";
    command("start");
    stopid := awaitstop(second, bytes);
    if (sys->read(preview, bytes, len bytes) != 1) {
        raise "fail: stop preview event";
    }
    command("step " + stopid);
    nextid := awaitstop(second, bytes);
    if (stopid == nextid)
        raise "fail: step reused stop id";
    if (sys->read(preview, bytes, len bytes) != 1) {
        raise "fail: step preview event";
    }
    command("continue " + nextid);
    sys->print("PASS FlashVM deferred debugger events through native Dis VFS\n");
}
