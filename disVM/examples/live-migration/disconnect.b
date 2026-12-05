# Copyright (c) 2026 bhgv
# EN: Prove a migrated job and its newly spawned worker can use local files after disconnect.
# RU: Проверить работу перенесённой задачи и её нового потомка с локальными файлами после обрыва.
implement Disconnect;
include "sys.m";
include "processctl.m";

Disconnect: module { init: fn(); };


# EN: Wait for an existing file in this resident's current VFS.
# RU: Дождаться файла в текущей VFS резидента.
waitfor(sys: Sys, path: string)
{
    while (sys->open(path, Sys->OREAD) == nil) {
        sys->sleep(20);
    }
}


# EN: Report a phase to an existing local output file, raising on a failed local write.
# RU: Сообщить о ходе в существующий локальный файл, возбудив исключение при ошибке записи.
record(sys: Sys, path, text: string)
{
    file := sys->open(path, Sys->OWRITE);
    if (file == nil || sys->fprint(file, "%s\n", text) != len text + 1) {
        raise sys->sprint("local result %s: %r", path);
    }
}


# EN: Start a new resident only after reaching the receiving workspace.
# RU: Создать нового резидента только после перехода в рабочую область получателя.
init()
{
    sys := load Sys Sys->PATH;
    control := load Processctl Processctl->PATH;
    sys->print("disconnect job ready\n");
    waitfor(sys, "/receiver-only");
    started := chan of int;
    spawn worker(sys, control, started);
    pid := <-started;
    record(sys, "/active.txt", "destination running");
    waitfor(sys, "/finish");
    if (sys->open("/programs/moved.dis", Sys->OREAD) == nil) {
        raise "local executable missing after disconnect";
    }
    if (control->killwait(pid) != Processctl->Retired) {
        raise "cannot stop local worker";
    }
    record(sys, "/result.txt", "local application completed");
}


# EN: Report its PID, write a local result after the cut, then wait for the parent or deadline.
# RU: Сообщить PID, записать локальный результат после обрыва и ждать команды родителя или таймера.
worker(sys: Sys, control: Processctl, started: chan of int)
{
    started <-= control->pid();
    waitfor(sys, "/pulse");
    record(sys, "/worker.txt", "worker ran");
    waitfor(sys, "/linger");
}
