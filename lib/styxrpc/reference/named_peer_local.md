# styxrpc_named_peer_local

[Русский](named_peer_local.ru.md) · [Declaration](../include/styxrpc/named_peer.h) · [Implementation](../src/named_peer.c)

```c
StyxRpcNamedPeer *styxrpc_named_peer_local(StyxRpcNamedRegistry *registry,
    unsigned msize, unsigned timeout, unsigned tags);
```

Include `styxrpc/named_peer.h` and link `StyxRpc::serve`.
Pass an initialized registry with a lifetime extending through the host.
`msize` requests the maximum complete Styx message in bytes, `timeout`
is the mount and regular operation timeout in milliseconds, and `tags`
bounds the outstanding requests on the mount.

The function starts one native dispatcher on a private Unix socket pair
and attaches its local client. It returns an owned host or `NULL` if setup
fails. Borrow the client using `styxrpc_named_peer_client`. Finish use of
the client before calling `styxrpc_named_peer_destroy`, which stops the
dispatcher and retires its fids. The caller frees the registry afterwards.

[Example exercised by the SDK test](../tests/named_peer.c) · [Private channel operations](private_channel.md)
