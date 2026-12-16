# Copyright (c) 2026 bhgv
# EN: Read and commit revisioned frames, and adapt named cells to typed Limbo values.
# RU: Читать и записывать кадры с ревизией и адаптировать ячейки к значениям Limbo.


# EN: Check the borrowed revision width and reserve the all-zero revision.
# RU: Проверить длину заимствованной ревизии и исключить нулевую.
validrevision(revision: array of byte): int
{
    if (len revision != Revision) {
        return 0;
    }
    for (i := 0; i < Revision; ++i) {
        if (revision[i] != byte 0) {
            return 1;
        }
    }
    return 0;
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.sample(cell: self ref Cell): (array of byte, array of byte)
{
    if (len cell.frame != Token+1) {
        raise "revision sample requires a root cell";
    }
    return sampleroot(cell);
}


# EN: Read the owning root even when cell denotes a member.
# RU: Прочитать корень, даже если cell обозначает член.
sampleroot(cell: ref Cell): (array of byte, array of byte)
{
    submit(cell.fd, Samplecell, nil);
    reply := readframe(cell.fd, Maxframe+Revision);
    if (len reply <= Revision || !validrevision(reply[:Revision])) {
        raise "invalid named cell sample";
    }
    return (reply[:Revision], reply[Revision:]);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.commit(cell: self ref Cell, revision, val: array of byte): int
{
    if (len cell.frame != Token+1) {
        raise "revision commit requires a root cell";
    }
    return commitroot(cell, revision, val);
}


# EN: Submit a graph revision internally for a root or a member edit.
# RU: Отправить ревизию графа при правке корня либо члена.
commitroot(cell: ref Cell, revision, val: array of byte): int
{
    return versionedwrite(cell, Commitcell, revision, val);
}


# EN: Send revision and value with the operation and consume its one-byte result.
# RU: Передать ревизию и значение с командой и прочитать однобайтный результат.
versionedwrite(cell: ref Cell, operation: int, revision, val: array of byte): int
{
    if (!validrevision(revision) || !len val || len val > Maxframe) {
        raise "invalid named cell commit";
    }
    body := array[Revision+len val] of byte;
    body[0:] = revision;
    body[Revision:] = val;
    submit(cell.fd, operation, body);
    reply := readframe(cell.fd, 1);
    if (len reply != 1 || int reply[0] > 1) {
        raise "invalid named cell commit result";
    }
    return int reply[0];
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.offer(cell: self ref Cell, revision: array of byte, val: ref Value): int
{
    if (len cell.frame != Token+1 || val == nil) {
        raise "authored offer requires a root cell and graph";
    }
    pick graph := val {
    Graph =>
        v := codec();
        return versionedwrite(cell, Offercell, revision, v->encode(graph));
    * =>
        raise "authored offer requires a graph";
    }
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.recvoffer(cell: self ref Cell): (array of byte, ref Value)
{
    if (len cell.frame != Token+1) {
        raise "authored offer requires a creator cell";
    }
    submit(cell.fd, Recvoffer, nil);
    reply := readframe(cell.fd, Maxframe+Revision);
    if (len reply == 1 && reply[0] == byte Null) {
        return (nil, nil);
    }
    if (len reply <= Revision || !validrevision(reply[:Revision]) || reply[Revision] != byte Snapshot) {
        raise "invalid authored cell offer";
    }
    v := codec();
    return (reply[:Revision], v->decode(reply[Revision:]));
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.getval(cell: self ref Cell): ref Value
{
    v := codec();
    frame := cell.get();
    if (len frame && frame[0] == byte Authoredgraph) {
        if (len frame <= Authoredprefix || !validrevision(frame[1:Authoredprefix])) {
            raise "invalid authored cell snapshot";
        }
        snapshot := array[len frame-Authoredprefix+1] of byte;
        snapshot[0] = byte Snapshot;
        snapshot[1:] = frame[Authoredprefix:];
        return v->decode(snapshot);
    }
    return v->decode(frame);
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
Cell.setval(cell: self ref Cell, val: ref Value)
{
    v := codec();
    cell.set(v->encode(val));
}


# EN/RU: See styxnamed.m. / См. styxnamed.m.
shareval(val: ref Value): ref Cell
{
    v := codec();
    return share(v->encode(val));
}
