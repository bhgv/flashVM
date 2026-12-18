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


# EN: Read both the declared numeric slot and the root's back-reference in DisVM.
# RU: Прочитать числовой слот объявления и обратную ссылку на корень в DisVM.
checkgraph(lease: ref Cell, expected: real, aliases, textbytes: int)
{
    pick val := lease.getval() {
    Graph =>
        graph := values->inspect(val.bytes);
        if (graph == nil) {
            raise "authored snapshot has no readable graph";
        }
        pick root := graph.root {
        Link =>
            node := graph.nodes[root.index];
            amount := 0;
            back := 0;
            note := 0;
            for (i := 0; i < len node.slots; ++i) {
                pick item := node.slots[i].value {
                Numeric =>
                    if (item.value == expected) {
                        amount = 1;
                    }
                Link =>
                    if (item.index == root.index) {
                        ++back;
                    }
                Textual =>
                    if (textbytes >= 3 && len item.bytes == textbytes &&
                            item.bytes[2] == byte 0 && item.bytes[textbytes-1] == byte 0) {
                        note = 1;
                    }
                }
            }
            if (amount && back == aliases && note == (textbytes != 0)) {
                return;
            }
        }
    }
    raise "authored graph did not preserve the expected slots";
}


# EN: Copy the received cyclic graph and change its numeric slot to a new value.
# RU: Скопировать полученный граф с циклами и изменить его числовой слот.
newgraph(lease: ref Cell): ref Value
{
    pick val := lease.getval() {
    Graph =>
        graph := values->inspect(val.bytes);
        pick root := graph.root {
        Link =>
            node := graph.nodes[root.index];
            for (i := 0; i < len node.slots; ++i) {
                pick item := node.slots[i].value {
                Numeric =>
                    if (item.value == 13.0) {
                        node.slots[i].value = ref Value.Numeric(51.0);
                        return values->build(graph);
                    }
                }
            }
        }
    }
    raise "cannot build a new authored proposal";
}


# EN: Require an affirmative acknowledgement at a named point in the exchange.
# RU: Потребовать подтверждение в указанной точке обмена.
acknowledged(port: ref RecordPort, where: string)
{
    pick ack := port.recv() {
    Boolval =>
        if (ack.value) {
            return;
        }
    }
    raise "missing acknowledgement for "+where;
}


# EN: Propose an edited graph, then retry after the owner has advanced the revision.
# RU: Предложить изменённый граф и обновить запрос после смены ревизии владельцем.
checknewgraph(port: ref RecordPort, cell: ref Cell)
{
    candidate := newgraph(cell);
    (revision, current) := cell.sample();
    if (len current <= Styxnamed->Authoredprefix || !cell.offer(revision, candidate) || cell.offer(revision, candidate)) {
        raise "authored cell did not queue exactly one proposal";
    }
    port.send(ref RecordMessage.Boolval(1));
    acknowledged(port, "stale offer");
    checkgraph(cell, 17.0, 2, 3);
    (revision, current) = cell.sample();
    if (!cell.offer(revision, candidate)) {
        raise "authored cell did not accept a later proposal";
    }
    port.send(ref RecordMessage.Boolval(1));
    acknowledged(port, "typed commit");
    checkgraph(cell, 51.0, 2, 3);
}


# EN: Publish proposed data as the next graph when Limbo owns the creator fid.
# RU: Опубликовать предложенные данные следующим графом, когда fid создателя у Limbo.
acceptproposal(cell: ref Cell)
{
    (revision, proposal) := cell.recvoffer();
    pick candidate := proposal {
    Graph =>
        wire := array[Styxnamed->Authoredprefix+len candidate.bytes] of {* => byte 0};
        wire[0] = byte Styxnamed->Authoredgraph;
        wire[Styxnamed->Authoredprefix-1] = byte 3;
        wire[Styxnamed->Authoredprefix:] = candidate.bytes;
        if (cell.commit(revision, wire)) {
            return;
        }
    }
    raise "Limbo creator could not commit the proposed graph";
}


# EN: Read two full graphs, replace the second with the first, and forward the lease.
# RU: Прочитать два полных графа, заменить второй первым и передать аренду.
checkauthored(port: ref RecordPort)
{
    cell := recvref(port);
    lease := cell.capture();
    (before, previous) := lease.sample();
    checkgraph(lease, 7.0, 2, 24576);
    port.send(ref RecordMessage.Boolval(1));
    pick ack := port.recv() {
    Boolval =>
        if (!ack.value) {
            raise "owner rejected a graph replacement";
        }
    * =>
        raise "missing acknowledgement of creator graph replacement";
    }
    (current, raw) := lease.sample();
    checkgraph(lease, 37.0, 0, 0);
    if (len raw <= Styxnamed->Authoredprefix || int raw[0] != Styxnamed->Authoredgraph ||
            lease.commit(before, previous) != 0 || lease.commit(current, previous) != 1) {
        raise "authored graph replacement was not atomic";
    }
    checkgraph(lease, 7.0, 2, 24576);
    port.send(ref RecordMessage.Reference(cell));
    forwarded := recvref(port);
    forwardlease := forwarded.capture();
    checkgraph(forwardlease, 13.0, 2, 3);
    forwardlease.close();
    checkgraph(lease, 13.0, 2, 3);
    withdrawn := cell.capture();
    rejected := 0;
    {
        withdrawn.set(previous);
    } exception {
    "*" =>
        rejected = 1;
    }
    withdrawn.close();
    if (!rejected) {
        raise "authored cell admitted an evicted graph";
    }
    checknewgraph(port, lease);
    mirror := named->sharegraph(previous);
    port.send(ref RecordMessage.Reference(mirror.view()));
    pick ack := port.recv() {
    Boolval =>
        if (!ack.value) {
            raise "FlashVM did not read the initial graph over Styx";
        }
    * =>
        raise "missing FlashVM graph acknowledgement";
    }
    mirror.set(raw);
    port.send(ref RecordMessage.Boolval(1));
    pick ack := port.recv() {
    Boolval =>
        if (!ack.value) {
            raise "FlashVM rejected the graph replacement";
        }
    * =>
        raise "missing FlashVM graph replacement acknowledgement";
    }
    checkgraph(mirror, 7.0, 2, 24576);
    acceptproposal(mirror);
    checkgraph(mirror, 91.0, 2, 3);
    port.send(ref RecordMessage.Boolval(1));
    mirror.close();
    forwarded.close();
    lease.close();
    cell.close();
    port.send(ref RecordMessage.Boolval(1));
}


# EN: Round-trip the lexical lease through the task and release the original reference.
# RU: Передать лексическую аренду через задачу и закрыть исходную ссылку.
checkasinc(port: ref RecordPort)
{
    cell := recvref(port);
    if (cell.asreal() != 6.0) {
        raise "wrong initial source asinc cell";
    }
    cell.putreal(31.0);
    port.send(ref RecordMessage.Boolval(1));
    worker := recvref(port);
    if (cell.asreal() != 42.0 || worker.asreal() != 42.0) {
        raise "the asinc task did not update the leased lexical cell";
    }
    worker.putreal(43.0);
    if (cell.asreal() != 43.0) {
        raise "the worker returned a copy of the lexical cell";
    }
    cell.close();
    if (worker.asreal() != 43.0) {
        raise "the worker lease ended with the original reference";
    }
    worker.close();
    port.send(ref RecordMessage.Boolval(1));
}


# EN: Receive the initial reference, optionally after prerequisite cell exchanges.
# RU: Принять начальную ссылку после предварительных обменов ячейками, если они запрошены.
recvfirst(port: ref RecordPort): ref Table
{
    pick msg := port.recv() {
    Reference =>
        return msg.target;
    Textval =>
        if (msg.value == "source-asinc-cell") {
            checkasinc(port);
            return recvfirst(port);
        }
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
