# Copyright (c) 2026 bhgv
# EN: Exchange live cells with an AS3 movie through an ordinary mounted channel.
# RU: Обменяться живыми ячейками с фильмом AS3 через обычный смонтированный канал.
implement Client;
include "sys.m";
include "styxnamed.m";

Client: module { init: fn(); };
sys: Sys; # File and console services.
named: Styxnamed; # Paired namespace and typed channel adapter.
values: Styxvalue; # Value codec used to publish the Limbo-owned cell.
Cell, RecordPort, RecordMessage, Table: import named;
Value: import values;

include "named_movie_upload.b";


# EN: Receive one reference and keep its independent lease.
# RU: Принять одну ссылку и удержать её независимую аренду.
recvref(port: ref RecordPort): ref Table
{
    pick msg := port.recv() {
    Reference =>
        return msg.target;
    * =>
        raise "expected an AVM2 cell";
    }
}


# EN: Check both directions, a stale revision and the received lease after close.
# RU: Проверить оба направления, устаревшую ревизию и жизнь ссылки после закрытия.
init()
{
    sys = load Sys Sys->PATH;
    named = load Styxnamed Styxnamed->PATH;
    values = load Styxvalue Styxvalue->PATH;
    if (named == nil || values == nil) {
        raise "cannot load Styxnamed or Styxvalue";
    }
    named->init();
    port := named->open("/avm2-cells");
    start("avm2-cells.swf");

    original := recvref(port);
    if (original.asreal() != 4.0) {
        raise "wrong initial AVM2 value";
    }
    original.putreal(41.0);
    lease := original.capture();
    (revision, previous) := lease.sample();
    port.send(ref RecordMessage.Boolval(1));
    returned := recvref(port);
    if (original.asreal() != 42.0 || returned.asreal() != 42.0 || lease.commit(revision, previous) != 0) {
        raise "the AVM2 write did not update the cell revision";
    }
    returned.close();
    lease.close();
    original.close();

    published := named->shareval(ref Value.Numeric(7.0));
    foreign := published.view();
    published.close();
    port.send(ref RecordMessage.Reference(foreign));
    foreign_alias := recvref(port);
    port.close();
    if (foreign.asreal() != 57.0 || foreign_alias.asreal() != 57.0) {
        raise "the received alias did not write the Limbo cell";
    }
    foreign.close();
    if (foreign_alias.asreal() != 57.0) {
        raise "the returned alias lost its lease";
    }
    foreign_alias.close();
    sys->print("PASS AVM2 live cells with DisVM\n");
}
