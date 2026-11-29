# Copyright (c) 2026 bhgv
# EN: Serve captured big and string fields without exposing their native storage.
# RU: Обслуживать захваченные поля big и string без выдачи нативного хранилища.


# EN: Service signed big requests on owner until stop, then retire node.
# RU: Обслуживать знаковые big у owner до stop, затем снять публикацию node.
servebig[T](node: ref Node, stop, stopped: chan of int, owner: T,
    access: ref fn(owner: T, operation: int, value: big): (int, big))
{
    {
        while ((request := nextrequest(node, stop, Bigbytes, 0)) != nil) {
            writing := request.operation == "w";
            input := big 0;
            if (writing) {
                input = bigword(request.buffer);
            }
            (ok, value) := access(owner, writing, input);
            if (!ok) {
                node.refuse(request);
                continue;
            }
            if (!writing) {
                putbig(request.buffer, value);
            }
            node.reply(request, Bigbytes);
        }
    } exception e {
    "*" =>
        ;
    }
    node.close();
    stopped <-= 1;
}


# EN: Service complete string values on owner, with no partial UTF-8 writes.
# RU: Обслуживать целые строки owner без записи частичных значений UTF-8.
servetext[T](node: ref Node, stop, stopped: chan of int, owner: T,
    access: ref fn(owner: T, operation: int, value: string): (int, string))
{
    {
        while ((request := nextrequest(node, stop, Textbytes, 1)) != nil) {
            writing := request.operation == "w";
            input: string;
            if (writing) {
                (ok, value) := textword(request.buffer);
                if (!ok) {
                    node.refuse(request);
                    continue;
                }
                input = value;
            }
            (ok, value) := access(owner, writing, input);
            if (!ok) {
                node.refuse(request);
                continue;
            }
            size := len request.buffer;
            if (!writing) {
                size = puttext(request.buffer, value);
            }
            if (size > 0) {
                node.reply(request, size);
            } else {
                node.refuse(request);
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
publishbigref[T](path: string, writable: int,
    captured: (T, ref fn(owner: T, operation: int, value: big): (int, big))): ref Field
{
    (owner, access) := captured;
    if (owner == nil || access == nil) {
        raise "missing Styxfield big owner or accessor";
    }
    (field, node) := prepare(path, writable, Styxmodref->Big, Bigbytes);
    spawn servebig(node, field.stop, field.stopped, owner, access);
    return field;
}


# EN/RU: See styxfield.m. / См. styxfield.m.
publishstringref[T](path: string, writable: int,
    captured: (T, ref fn(owner: T, operation: int, value: string): (int, string))): ref Field
{
    (owner, access) := captured;
    if (owner == nil || access == nil) {
        raise "missing Styxfield string owner or accessor";
    }
    (field, node) := prepare(path, writable, Styxmodref->String, Textbytes);
    spawn servetext(node, field.stop, field.stopped, owner, access);
    return field;
}
