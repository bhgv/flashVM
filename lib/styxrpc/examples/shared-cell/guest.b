# Copyright (c) 2026 bhgv
# EN: Hold a Limbo alias to the C host's cell and verify the same value through both leases.
# RU: Удержать ссылку Limbo на ячейку C и проверить общее значение через обе аренды.
implement Guest;
include "sys.m";
include "styxnamed.m";

Guest: module { init: fn(); };
sys: Sys; # Supplies namespace binding and output.
named: Styxnamed; # Opens named channels and attaches cell descriptors.
RecordPort, RecordMessage, Cell, Table: import named;


# EN: Read the exact Boolean frame through the borrowed lease and compare its value.
# RU: Прочитать точный кадр Boolean через заимствованную аренду и сверить значение.
check(cell: ref Cell, expected: int)
{
    frame := cell.get(); # Fetch a fresh value through the Limbo lease.
    if (len frame != 2 || int frame[0] != Styxnamed->Boolean || int frame[1] != expected) {
        raise "unexpected shared cell Boolean";
    }
}


# EN: Receive the typed notification and compare it with the borrowed expected text.
# RU: Принять типизированное уведомление и сверить переданную ожидаемую строку.
await(port: ref RecordPort, expected: string)
{
    pick note := port.recv() {
    Textval =>
        if (note.value == expected) {
            return;
        }
    }
    raise "unexpected notification";
}


# EN: Adopt the received reference as a Cell independent of the inspection view.
# RU: Принять ссылку как Cell с собственной арендой и закрыть представление.
receive_cell(port: ref RecordPort): ref Cell
{
    pick packet := port.recv() {
    Reference =>
        cell := packet.target.capture(); # Keep a lease for the following typed edits.
        packet.target.close(); # Release the view's independently attached lease.
        return cell;
    }
    raise "expected a cell reference";
}


# EN: Confirm d was consumed, then stay attached while the host reads e.
# The host independently checks e, even if shutdown interrupts the final wait.
# RU: Подтвердить получение d и удерживать подключение, пока хост читает e.
# Хост проверяет e даже при разрыве соединения во время последнего ожидания.
finish(port: ref RecordPort)
{
    {
        port.send(ref RecordMessage.Textval("e"));
        extra := port.recv();
    } exception {
        "invalid named channel request" or "named channel request failed:*"
        or "named channel reply failed:*" or "seek named channel reply:*" =>
            return;
    }
    raise "unexpected extra message after host completion";
}


# EN: Use the raw mount's named service and verify C sees the same cell.
# RU: Использовать именную службу raw-монтирования и проверить общую с C ячейку.
init()
{
    sys = load Sys Sys->PATH;
    named = load Styxnamed Styxnamed->PATH;
    if (named == nil) {
        raise "cannot load styxnamed.dis";
    }
    if (sys->bind("/device", "/", Sys->MBEFORE) < 0) {
        raise sys->sprint("cannot expose the mounted .channels service: %r");
    }
    named->init();
    port := named->open("/settings");
    cell := receive_cell(port); # Adopt the value received through the ordinary typed port.
    check(cell, 1);
    cell.set(array[] of {byte Styxnamed->Boolean, byte 0});
    check(cell, 0);
    port.send(ref RecordMessage.Textval("a"));
    await(port, "r"); # The host already verified a cancelled write and committed a new one.
    check(cell, 1);
    cell.close();
    port.send(ref RecordMessage.Textval("c"));
    await(port, "d"); # The host has checked token revocation with both leases closed.
    finish(port);
    port.close();
    sys->print("PASS Limbo observed both values through the same lease\n");
}
