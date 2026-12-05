# Copyright (c) 2026 bhgv
# EN: Move a spawned pair using distinct descriptor mappings at the same guest number.
# RU: Перенести пару процессов с разными отображениями одного гостевого номера дескриптора.
implement FileTables;
include "sys.m";
include "processctl.m";

FileTables: module { init: fn(); };


# EN: Open the input, alias its cursor at descriptor 15, and return that alias.
# RU: Открыть входной файл, создать алиас его позиции под номером 15 и вернуть алиас.
openinput(sys: Sys, name: string): ref Sys->FD
{
    file := sys->open(name, Sys->OREAD);
    if (file == nil || sys->dup(file.fd, 15) != 15) {
        raise sys->sprint("alias input: %r");
    }
    return sys->fildes(15);
}


# EN: Read one exact byte from the borrowed file cursor.
# RU: Прочитать один точный байт из заимствованной позиции файла.
expect(sys: Sys, file: ref Sys->FD, value: byte)
{
    buffer := array[1] of byte;
    if (file == nil || sys->read(file, buffer, 1) != 1 || buffer[0] != value) {
        raise sys->sprint("wrong descriptor or offset: %r");
    }
}


# EN: Keep the child's own view and an open wrapper across the migration cut.
# RU: Сохранить собственную таблицу потомка и открытую оболочку при переносе.
child(sys: Sys, control: Processctl, ready, proceed, done: chan of int)
{
    file := openinput(sys, "/child-input");
    expect(sys, file, byte 'b');
    ready <-= control->pid();
    <-proceed;
    expect(sys, sys->fildes(15), byte 'B');
    if (file.fd != 15) {
        raise "child descriptor number changed";
    }
    done <-= control->pid();
    <-proceed;
}


# EN: Exercise both aliased cursors after restoration in the same migrated job.
# RU: Проверить обе связанные позиции после восстановления одной перенесённой задачи.
init()
{
    sys := load Sys Sys->PATH;
    control := load Processctl Processctl->PATH;
    file := openinput(sys, "/parent-input");
    expect(sys, file, byte 'a');
    ready := chan of int;
    proceed := chan of int;
    done := chan of int;
    spawn child(sys, control, ready, proceed, done);
    pid := <-ready;
    sys->print("detached descriptors ready\n");
    while (sys->open("/proceed", Sys->OREAD) == nil) {
        sys->sleep(20);
    }
    expect(sys, file, byte 'A');
    proceed <-= 1;
    if (<-done != pid || control->killwait(pid) != Processctl->Retired) {
        raise "child process identity changed";
    }
    output := sys->open("/provider-result.txt", Sys->OWRITE);
    if (output == nil || sys->fprint(output, "independent descriptor tables\n") != 30) {
        raise "cannot report exact descriptor tables";
    }
}
