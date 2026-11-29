# styxrpc_named_open_nested_srecord_until

[Русский](named_open_nested_srecord_until.ru.md) · [Header](../include/styxrpc/named_srecord.h)

```c
StyxRpcIoOutcome styxrpc_named_open_nested_srecord_until(struct StyxClient *session,
    const char *path, unsigned slots, StyxRpcVfsFile **out, StyxRpcNamedStop stop, void *state);
```

Open a named port with complete typed child records. `session` is an attached client, `path` is absolute and `slots` is 0–8. The stop hook borrows `state` until the call returns. All participants agree on the profile and slots. On success `out` owns the port, which the caller retires with `styxrpc_vfs_close`. On refusal or cancellation `out` is unchanged. Link `StyxRpc::launch`.
