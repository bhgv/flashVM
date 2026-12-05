# Copyright (c) 2026 bhgv
# EN: Finish a native socket read at the cut, then continue on the exact same stream.
# RU: Завершить нативное чтение сокета на границе и продолжить с тем же потоком.
implement Nativewait;
include "sys.m";

Nativewait: module { init: fn(); };


# EN: Wait for a file visible only at the destination, allowing snapshots between operations.
# RU: Дождаться файла, видимого только получателю, допуская снимки между операциями.
awaitfinish(sys: Sys)
{
    while (sys->open("/finish", Sys->OREAD) == nil) {
        delay := 0;
        for (i := 0; i < 1000; i++) {
            delay += i;
        }
        if (delay != 499500) {
            raise "invalid test delay";
        }
    }
}


# EN: Receive a prefix during freeze and send the final reply through the forwarded descriptor.
# RU: Принять начальные байты во время остановки и ответить через прокинутый дескриптор.
readstream(sys: Sys, socket: ref Sys->FD)
{
    prefix := array[2] of byte;
    sys->print("waiting on native read\n");
    if (sys->readn(socket, prefix, len prefix) != len prefix || string prefix != "AB") {
        raise "pending native read lost its original prefix";
    }
    awaitfinish(sys);
    rest := array[2] of byte;
    if (sys->readn(socket, rest, len rest) != len rest || string rest != "CD" ||
        sys->write(socket, prefix, len prefix) != len prefix ||
        sys->write(socket, rest, len rest) != len rest) {
        raise "resumed read used the wrong stream or offset";
    }
}


# EN: Finish a large write before the cut and send a different record after resuming.
# RU: Завершить большую запись до переноса и отправить другую запись после возобновления.
writestream(sys: Sys, socket: ref Sys->FD)
{
    payload := array[65536] of byte;
    sys->print("waiting on native write\n");
    if (sys->write(socket, payload, len payload) != len payload) {
        raise "pending native write was not fully acknowledged";
    }
    awaitfinish(sys);
    if (sys->write(socket, array of byte "END", 3) != 3) {
        raise "resumed write lost the original stream";
    }
}


# EN: Select the socket scenario and report that the continuation finished on the peer.
# RU: Выбрать сценарий сокета и подтвердить завершение продолжения на получателе.
init()
{
    sys := load Sys Sys->PATH;
    socket := sys->fildes(0);
    if (socket == nil) {
        raise sys->sprint("missing delegated stream: %r");
    }
    if (sys->open("/write-mode", Sys->OREAD) != nil) {
        writestream(sys, socket);
    } else {
        readstream(sys, socket);
    }
    result := sys->open("/provider-result.txt", Sys->OWRITE);
    if (result == nil || sys->fprint(result, "exact local waits\n") != 18) {
        raise "cannot report resumed native wait";
    }
}
