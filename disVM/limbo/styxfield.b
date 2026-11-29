# Copyright (c) 2026 bhgv
# EN: Run typed scalar field access on a dedicated Limbo process over Styxnodes.
# RU: Обращаться к скалярному полю в выделенном процессе Limbo через Styxnodes.
implement Styxfield;
include "sys.m";
include "styxnamed.m";
include "styxfield.m";
include "styxnodes.m";

sys: Sys; # Loaded for the owner delay.
nodes: Styxnodes; # Positioned publication and owner mailbox.
refs: Styxmodref; # Exact typed paired lease.
Node, Request: import nodes;
Cell: import refs;
Wordbytes: con 4; # Signed Int32BE export extent.
Idlems: con 10; # Delay between empty owner polls.


# EN/RU: See styxfield.m. / См. styxfield.m.
init()
{
    sys = load Sys Sys->PATH;
    nodes = load Styxnodes Styxnodes->PATH;
    refs = load Styxmodref Styxmodref->PATH;
    if (sys == nil || nodes == nil || refs == nil) {
        raise "cannot load Styxfield dependencies";
    }
    nodes->init();
    refs->init();
}


# EN: Decode one complete signed Int32 value from the borrowed buffer.
# RU: Декодировать одно полное знаковое Int32 из заимствованного буфера.
word(bytes: array of byte): int
{
    n := int bytes[0];
    if (n >= 128) {
        n -= 256;
    }
    for (i := 1; i < Wordbytes; ++i) {
        n = (n << 8) | int bytes[i];
    }
    return n;
}


# EN: Poll until one offset-zero operation is available or the owner is stopped.
# Reject unsupported directions and read capacities before reaching an accessor.
# RU: Ждать операцию с нулевым смещением либо остановку владельца.
# Отклонять неверное направление и размер чтения до вызова функции доступа.
nextrequest(node: ref Node, stop: chan of int, extent: int, variable: int): ref Request
{
    for (;;) {
        alt {
        <-stop =>
            return nil;
        * =>
            (request, at) := nodes->pollat(node);
            if (request == nil) {
                sys->sleep(Idlems);
            } else if (at == big 0 && ((request.operation == "r" && len request.buffer == extent) ||
                (request.operation == "w" && (variable || len request.buffer == extent)))) {
                return request;
            } else {
                node.refuse(request);
            }
        }
    }
}


# EN: Run one admitted Int32 access on owner and confirm only complete values.
# RU: Выполнить допустимое обращение Int32 к owner и подтвердить полное значение.
transfer[T](node: ref Node, request: ref Request, owner: T,
    access: ref fn(owner: T, operation, value: int): (int, int))
{
    writing := request.operation == "w";
    in: int;
    if (writing) {
        in = word(request.buffer);
    }
    (ok, value) := access(owner, writing, in);
    if (ok != 1) {
        node.refuse(request);
        return;
    }
    if (!writing) {
        for (i := Wordbytes-1; i >= 0; --i) {
            request.buffer[i] = byte value;
            value >>= 8;
        }
    }
    node.reply(request, Wordbytes);
}


# EN: Own the original receiver and run its operations in one dedicated process.
# Break on explicit retirement. The final ack follows withdrawal and FD release.
# RU: Удерживать исходного владельца и выполнять его операции в одном процессе.
# При остановке снять публикацию и освободить FD перед подтверждением.
serve[T](node: ref Node, stop, stopped: chan of int, owner: T,
    access: ref fn(owner: T, operation, value: int): (int, int))
{
    {
        while ((request := nextrequest(node, stop, Wordbytes, 0)) != nil) {
            transfer(node, request, owner, access);
        }
    } exception e {
    "*" =>
        ;
    }
    node.close();
    stopped <-= 1;
}


# EN: Reserve path and capture an exact typed export or remove the partial publication.
# RU: Занять путь и захватить точный типизированный экспорт либо убрать частичную публикацию.
prepare(path: string, writable, kind, extent: int): (ref Field, ref Node)
{
    if (nodes == nil || refs == nil || len path < 2 || path[0] != '/' ||
        (writable != 0 && writable != 1)) {
        raise "invalid Styxfield publication";
    }
    permissions := "r";
    if (writable) {
        permissions = "rw";
    }
    node := nodes->publishat(path, permissions, big extent);
    {
        cell := refs->capturelocaltyped(path[1:], writable, kind);
        stop := chan[1] of int;
        stopped := chan[1] of int;
        return (ref Field(stop, stopped, cell), node);
    } exception e {
    "*" =>
        node.close();
        raise e;
    }
}


# EN/RU: See styxfield.m. / См. styxfield.m.
publishint[T](path: string, writable: int, owner: T,
    access: ref fn(owner: T, operation, value: int): (int, int)): ref Field
{
    if (owner == nil || access == nil) {
        raise "missing Styxfield Int32 owner or accessor";
    }
    (field, node) := prepare(path, writable, Styxmodref->Int, Wordbytes);
    spawn serve(node, field.stop, field.stopped, owner, access);
    return field;
}


# EN/RU: See styxfield.m. / См. styxfield.m.
publishintref[T](path: string, writable: int,
    captured: (T, ref fn(owner: T, operation, value: int): (int, int))): ref Field
{
    (owner, access) := captured;
    return publishint(path, writable, owner, access);
}


# EN/RU: See styxfield.m. / См. styxfield.m.
Field.close(field: self ref Field)
{
    if (field.stop != nil) {
        stop := field.stop;
        field.stop = nil;
        field.reference.close();
        stop <-= 1;
        <-field.stopped;
        field.stopped = nil;
    }
}


include "styxmodref_value.b";
include "styxfield_scalars.b";
include "styxfield_groups.b";
include "styxfield_rows.b";
include "styxfield_projection.b";
include "styxfield_record_arrays.b";
include "styxfield_arrays.b";
