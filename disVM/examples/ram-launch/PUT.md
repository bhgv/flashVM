# Styxupload.put

[Русский](PUT.ru.md) · [API](API.md)

Load `Styxupload` from `styxupload.dis` and include `sys.m` and `styxupload.m`.

```limbo
put: fn(mount, name: string, source: ref Sys->FD, size: big): int;
```

Pass an absolute mount path, a reserved basename, an open read descriptor at its current position and the positive byte count. The call consumes bytes from that position and borrows the descriptor. It can block and closes its own remote writer on return. Result `1` confirms storage, `0` indicates refusal or premature EOF, and `-1` means the remote write is unconfirmed. Keep the connection alive after return.

Example: `status := upload->put("/peer", "job.dis", input, length);`

[Implementation](../../limbo/styxupload.b) · [Upload by path](PUTFILE.md)
