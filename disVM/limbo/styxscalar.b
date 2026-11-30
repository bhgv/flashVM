# Copyright (c) 2026 bhgv
# EN: Convert one synchronous scalar call into ordinary VFS reads and writes.
# RU: Преобразовать синхронный скалярный вызов в чтение и запись через VFS.
implement Styxscalar;
include "sys.m";
include "styxscalar.m";
include "unibus.m";

Scalarbytes: con 9; # Kind byte followed by a signed 64-bit value.


# EN: Encode one scalar using the same UniBus codec as mounted RPC.
# RU: Закодировать скаляр тем же кодеком UniBus, что и смонтированный RPC.
frame(tag: big, kind: byte, value: big): array of byte
{
    codec := load Unibus Unibus->PATH;
    if (codec == nil) {
        raise "missing UniBus codec";
    }
    body := array[Scalarbytes] of byte;
    body[0] = kind;
    for (i := Scalarbytes-1; i > 0; i--) {
        body[i] = byte value;
        value >>= 8;
    }
    return codec->srecordpack(tag, body);
}


# EN: Validate the route tag before constructing a record.
# RU: Проверить тег маршрута перед построением записи.
validate(tag: big)
{
    if (tag <= big 0 || tag > big 16rFFFFFFFF) {
        raise "invalid scalar route tag";
    }
}


# EN: Send one record on a borrowed write FD. No replay after a write failure.
# RU: Отправить одну запись через заимствованный FD записи. Без повтора при ошибке.
send(sys: Sys, fd: ref Sys->FD, tag: big, kind, value: int)
{
    validate(tag);
    if (kind < 1 || kind > 3 || fd == nil || sys == nil) {
        raise "invalid scalar send";
    }
    outgoing := frame(tag, byte kind, big value);
    if (sys->write(fd, outgoing, len outgoing) != len outgoing) {
        raise "remote scalar call outcome unknown";
    }
}


# EN: Receive one checked scalar from a borrowed read FD. Wait only while the
# native inbox reports pending, up to three seconds between provider reads.
# RU: Принять проверенный scalar через заимствованный FD чтения. Ожидать до
# трёх секунд между чтениями, пока нативный приёмник сообщает об ожидании.
take(sys: Sys, fd: ref Sys->FD, tag: big): (int, int)
{
    validate(tag);
    if (fd == nil || sys == nil) {
        raise "invalid scalar receive";
    }
    incoming := array[32] of byte;
    start := sys->millisec();
    n := sys->read(fd, incoming, len incoming);
    while (n < 0 && sys->sprint("%r") == "native input temporarily unavailable" &&
           sys->millisec() - start < 3000) {
        sys->sleep(10);
        n = sys->read(fd, incoming, len incoming);
    }
    if (n <= Scalarbytes) {
        raise "remote scalar reply unavailable";
    }
    result := big 0;
    for (i := n - 8; i < n; i++) {
        result = (result << 8) | big incoming[i];
    }
    kind := int incoming[n-Scalarbytes];
    expected := frame(tag, byte kind, result);
    if (len expected != n || kind < 1 || kind > 3 || big int result != result) {
        raise "invalid scalar reply";
    }
    for (i = 0; i < n; i++) {
        if (expected[i] != incoming[i]) {
            raise "invalid scalar reply";
        }
    }
    return (kind, int result);
}


# EN: Exchange one record using preauthorized VFS names. Both opens precede submission.
# RU: Обменять одну запись по выданным именам VFS. Оба файла открываются до отправки.
call(request, reply: string, requesttag, replytag: big, value: int): int
{
    validate(requesttag);
    validate(replytag);
    sys := load Sys Sys->PATH;
    input := sys->open(reply, Sys->OREAD);
    output := sys->open(request, Sys->OWRITE);
    if (input == nil || output == nil) {
        raise "remote scalar call not sent";
    }
    send(sys, output, requesttag, 1, value);
    (kind, result) := take(sys, input, replytag);
    if (kind == 3) {
        raise "remote scalar owner error";
    }
    if (kind != 2) {
        raise "invalid scalar reply";
    }
    return result;
}
