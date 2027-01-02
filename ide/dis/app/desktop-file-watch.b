# Copyright (c) 2027 bhgv
# EN: Per-dialog directory subscriptions over the existing named-channel transport.
# RU: Подписки файловых диалогов в существующем транспорте именованных каналов.

include "dirnotify.m";


# EN: Announce support, then send one invalidation per admitted kernel batch.
# A dead subscription is killed by the controller, cancelling its pending read/send.
# RU: Подтвердить подписку и посылать событие на каждую порцию изменений.
# Контроллер отменяет чтение или отправку при снятии подписки.
filewatchdeliver(sys: Sys, control: Processctl, port: ref RecordPort, fd: ref Sys->FD,
    token, state, stamp: string, ready: chan of int)
{
    ready <-= control->pid();
    textsend(port, state + token + stamp);
    if (fd == nil) {
        return;
    }
    data := array[1] of byte;
    while (sys->read(fd, data, len data) == len data) {
        textsend(port, "C" + token);
    }
}


# EN: Read control records on a child so the manager can also accept shutdown.
# RU: Читать команды в отдельном процессе, чтобы координатор мог принять остановку.
filewatchcommands(control: Processctl, port: ref RecordPort, output: chan of string, ready: chan of int)
{
    ready <-= control->pid();
    for (;;) {
        output <-= textrecv(port);
    }
}


# EN: Replace one dialog's subscription using increasing tokens. Register
# it before acknowledging, and include the directory revision at registration.
# RU: Заменять подписку по возрастающему номеру. При подтверждении передавать
# версию каталога после регистрации нативного наблюдателя.
filewatchserve(control: Processctl, ready: chan of int, lane: int, stop: chan of int)
{
    commands, events: ref RecordPort;
    {
        commands = textnamed->open("/ide-dir-sub-" + string lane);
        events = textnamed->open("/ide-dir-event-" + string lane);
    } exception {
        * => ready <-= 0; return;
    }
    sys := load Sys Sys->PATH;
    notify := load Dirnotify Dirnotify->PATH;
    childready := chan of int;
    incoming := chan of string;
    spawn filewatchcommands(control, commands, incoming, childready);
    reader := <-childready;
    ready <-= control->pid();
    child := 0;
    previous := "";
    for (;;) {
        command: string;
        alt {
        command = <-incoming =>
            ;
        finish := <-stop =>
            if (child > 0) {
                control->killwait(child);
            }
            control->killwait(reader);
            stop <-= finish;
            return;
        }
        if (len command < 8 || command[:8] <= previous) {
            continue;
        }
        token := command[:8];
        previous = token;
        if (child > 0) {
            control->killwait(child);
            child = 0;
        }
        path := command[8:];
        watch: ref Sys->FD;
        state := "X";
        stamp := "";
        if (path != "") {
            state = "U";
            if (notify != nil && chooserpath(path)) {
                directory := sys->open(path, Sys->OREAD);
                if (directory != nil) {
                    watch = notify->watch(directory);
                    if (watch != nil) {
                        (status, info) := sys->fstat(directory);
                        if (status >= 0) {
                            stamp = viewerrevision(sys, info);
                        }
                    }
                }
            }
            if (watch != nil) {
                state = "A";
            }
        }
        spawn filewatchdeliver(sys, control, events, watch, token, state, stamp, childready);
        child = <-childready;
        watch = nil;
    }
}
