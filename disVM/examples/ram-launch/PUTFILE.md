# Styxupload.putfile

[Русский](PUTFILE.ru.md) · [API](API.md)

Declare `putfile: fn(mount, name, path: string): int` from `styxupload.m`. The function opens the source VFS `path` for reading, uses the length of that same open object and closes the source after [`put`](PUT.md). The path can be absolute or relative to the caller's working directory. It requires a positive-length file readable to EOF. It returns the same status values as `put`, or `0` on a local open/stat failure.

```limbo
upload := load Styxupload Styxupload->PATH;
status := upload->putfile("/peer", "job.dis", "./job.dis");
```

[Runnable Limbo example](caller.b) · [Implementation](../../limbo/styxupload.b)
