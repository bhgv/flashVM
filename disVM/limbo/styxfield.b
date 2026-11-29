# Copyright (c) 2026 bhgv
# EN: Run typed Int32 field access on a dedicated Limbo process over Styxnodes.
# RU: Обращаться к полю Int32 в выделенном процессе Limbo через Styxnodes.
implement Styxfield;
include "sys.m";
include "styxmodref.m";
include "styxfield.m";
include "styxnodes.m";

sys: Sys; # Loaded for the owner delay.
nodes: Styxnodes; # Positioned publication and owner mailbox.
refs: Styxmodref; # Exact paired Int32 lease.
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


# EN: Run the typed accessor for one whole operation. Reject invalid geometry
# and callback refusals without reporting a successful transfer.
# RU: Выполнить типизированный обработчик полной операции. Неверные смещения
# и отказ обработчика не подтверждать как успешную передачу.
transfer[T](node: ref Node, request: ref Request, at: big, owner: T,
    access: ref fn(owner: T, operation, value: int): (int, int))
{
    if (at != big 0 || len request.buffer != Wordbytes ||
        (request.operation != "r" && request.operation != "w")) {
        node.refuse(request);
        return;
    }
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
        ownerloop: for (;;) {
            alt {
            <-stop =>
                break ownerloop;
            * =>
                (request, at) := nodes->pollat(node);
                if (request == nil) {
                    sys->sleep(Idlems);
                } else {
                    transfer(node, request, at, owner, access);
                }
            }
        }
    } exception e {
    "*" =>
        ;
    }
    node.close();
    stopped <-= 1;
}


# EN/RU: See styxfield.m. / См. styxfield.m.
publishint[T](path: string, writable: int, owner: T,
    access: ref fn(owner: T, operation, value: int): (int, int)): ref Field
{
    if (nodes == nil || refs == nil || len path < 2 || path[0] != '/' ||
        (writable != 0 && writable != 1) || owner == nil || access == nil) {
        raise "invalid Styxfield Int32 publication";
    }
    permissions := "r";
    if (writable) {
        permissions = "rw";
    }
    node := nodes->publishat(path, permissions, big Wordbytes);
    {
        cell := refs->capturelocal(path[1:], writable);
        stop := chan[1] of int;
        stopped := chan[1] of int;
        field := ref Field(stop, stopped, cell);
        spawn serve(node, stop, stopped, owner, access);
        return field;
    } exception e {
    "*" =>
        node.close();
        raise e;
    }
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
