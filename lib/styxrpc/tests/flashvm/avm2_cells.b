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
Value, Node, DataGraph: import values;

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


# EN: Reject a fraction on an attached uint cell, then exchange valid boundary values.
# RU: Отклонить дробь для полученной ячейки uint и обменяться допустимыми граничными значениями.
checktyped(port: ref RecordPort)
{
    cell := recvref(port);
    if (cell.asreal() != 2.0) {
        raise "wrong initial AVM2 uint value";
    }
    attempt := cell.capture();
    rejected := 0;
    {
        attempt.set(values->encode(ref Value.Numeric(2.5)));
    } exception {
    "*" =>
        rejected = 1;
    }
    attempt.close();
    if (!rejected || cell.asreal() != 2.0) {
        raise "typed Styx cell admitted a fraction";
    }
    cell.putreal(4294967295.0);
    port.send(ref RecordMessage.Boolval(1));
    forwarded := recvref(port);
    if (cell.asreal() != 4294967294.0 || forwarded.asreal() != 4294967294.0) {
        raise "owner coercion did not preserve the typed lease";
    }
    forwarded.close();
    cell.close();
    port.send(ref RecordMessage.Boolval(1));
}


# EN: Reject a marker write, clear the authored cell and observe its replacement.
# RU: Отклонить запись маркера, обнулить классовую ячейку и увидеть новое значение.
checkauthored(port: ref RecordPort)
{
    cell := recvref(port);
    attempt := cell.capture();
    (before, marker) := attempt.sample();
    if (cell.asstring() != "0000000000000001") {
        raise "wrong initial authored marker";
    }
    rejected := 0;
    {
        attempt.set(marker);
    } exception {
    "*" =>
        rejected = 1;
    }
    attempt.close();
    lease := cell.capture();
    if (!rejected || cell.asstring() != "0000000000000001" ||
            lease.commit(before, values->encode(ref Value.Nullval(0))) != 1) {
        raise "authored cell lost the creator's write authority";
    }
    port.send(ref RecordMessage.Reference(cell));
    forwarded := recvref(port);
    if (cell.asstring() != "0000000000000003" || forwarded.asstring() != cell.asstring()) {
        raise "missing authored replacement on the original peer lease";
    }
    forwarded.close();
    lease.close();
    cell.close();
    port.send(ref RecordMessage.Boolval(1));
}


# EN: Receive the initial reference, optionally after typed slot exchanges.
# RU: Принять начальную ссылку, при наличии сначала обменявшись типизированными слотами.
recvfirst(port: ref RecordPort): ref Table
{
    pick msg := port.recv() {
    Reference =>
        return msg.target;
    Textval =>
        if (msg.value == "typed-avm2-cell") {
            checktyped(port);
            return recvfirst(port);
        }
        if (msg.value == "authored-avm2-cell") {
            checkauthored(port);
            return recvfirst(port);
        }
        if (msg.value == "static-avm2-cell") {
            cell := recvref(port);
            if (cell.asreal() != 6.0) {
                raise "wrong initial AVM2 static value";
            }
            cell.putreal(31.0);
            cell.close();
            port.send(ref RecordMessage.Boolval(1));
            return recvref(port);
        }
    }
    raise "expected an AVM2 reference or a static slot exchange";
}


# EN: Check the cancellation handshake before accepting the next live cell.
# RU: Проверить обмен при отмене перед приёмом следующей живой ячейки.
recvcancelled(port: ref RecordPort): ref Table
{
    pick msg := port.recv() {
    Reference =>
        return msg.target;
    Textval =>
        if (msg.value == "cancel-worker") {
            pick answer := port.recv() {
            Textval =>
                if (answer.value != "worker-cancelled") {
                    raise "wrong cancellation acknowledgement";
                }
            * =>
                raise "missing cancellation acknowledgement";
            }
            port.send(ref RecordMessage.Boolval(1));
            return recvref(port);
        }
    }
    raise "expected a cell or worker cancellation request";
}


# EN: Accept the old scalar reply or supply the live enumeration operands on request.
# RU: Принять прежний скалярный ответ или по запросу выдать живые операнды перечисления.
recvupdated(port: ref RecordPort): ref Table
{
    pick msg := port.recv() {
    Reference =>
        return msg.target;
    Textval =>
        if (msg.value == "second-worker-cell") {
            extra := named->shareval(ref Value.Numeric(11.0));
            extra_view := extra.view();
            extra.close();
            port.send(ref RecordMessage.Reference(extra_view));
            returned := recvcancelled(port);
            if (extra_view.asreal() != 14.0 || returned.asreal() != 14.0) {
                raise "second Limbo cell did not cross the worker graph";
            }
            extra_view.close();
            returned.close();
            return recvref(port);
        }
        text := named->shareval(ref Value.Textual(array of byte "text:Я🙂50"));
        view := text.view();
        text.close();
        port.send(ref RecordMessage.Reference(view));
        changed := recvref(port);
        if (view.asstring() != "TEXT:Я🙂" || changed.asstring() != view.asstring()) {
            raise "wrong AVM2 text through live lease";
        }
        changed.close();
        view.close();
        return recvref(port);
    Boolval =>
        fields := array[] of {
            Styxvalue->Field("base", ref Value.Numeric(40.0)),
            Styxvalue->Field("extra", ref Value.Numeric(10.0))
        };
        node := ref Node(Styxvalue->Objectkind, big 0, fields, nil, nil);
        graph := values->build(ref DataGraph(ref Value.Link(0), array[] of {node}));
        published := named->shareval(graph);
        plan := published.view();
        published.close();
        port.send(ref RecordMessage.Reference(plan));
        result := recvref(port);
        plan.close();
        return result;
    * =>
        raise "expected an AVM2 cell or an enumeration request";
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
    values->init();
    port := named->open("/avm2-cells");
    start("avm2-cells.swf");

    original := recvfirst(port);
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
    foreign_alias := recvupdated(port);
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
