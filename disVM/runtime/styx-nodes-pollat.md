# Styxnodes.pollat

[Русский](styx-nodes-pollat.ru.md) · [Positioned nodes](STYX-NODE-OFFSETS.md) · [Declaration](../module/styxnodes.m#L76) · [Implementation](../limbo/styxnodes.b#L132)

```limbo
pollat: fn(node: ref Node): (ref Request, big);
```

Check the borrowed publication `node` once for a request on its owner
process. The result is one owned request and its byte offset. A nil or
closed node, or a publication with nothing queued, returns `(nil, big 0)`.
The check performs one read of the registration fd and returns without
waiting for a new request. A failed read or malformed owner frame raises
an exception.

Only one owner may read each node at a time. Reply to a claimed request
once with [Node.reply](styx-nodes-reply.md) or
[Node.refuse](styx-nodes-refuse.md). For waiting until a request is ready,
use [recvat](styx-nodes-recvat.md).

```limbo
(request, offset) := nodes->pollat(node); # Check once before handling other work.
if (request != nil) {
    node.refuse(request); # Decline this request in this minimal example.
}
```

[Owner loop with shutdown](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md)
