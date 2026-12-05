# Styxupload.putram

[Русский](PUTRAM.ru.md) · [API](API.md)

```limbo
include "sys.m";
include "styxupload.m";

putram: fn(mount, name: string, source: ref Sys->FD, size: big): int;
```

Load the packaged `styxupload.dis`. `mount` is the absolute VFS mountpoint
of a DisVM connection with a [RAM directory](RAM-FILES.md). `name` is a new
UTF-8 basename. `source` is a borrowed readable descriptor at its current
position, and `size` is the nonnegative exact number of bytes to send.
For zero bytes `source` can be nil.

The function can wait for source reads and Styx writes. It advances the
source cursor and closes its own upload fid on return. A result of `1`
confirms completion, `0` means an invalid request or unavailable input or
endpoint, and `-1` means a write could not be confirmed. Incomplete files
remain invisible. A completed file stays in the receiving RAM directory
for the session.

```limbo
status := upload->putram("/peer", "empty", nil, big 0);
```

[Implementation](../../limbo/styxupload.b) · [Upload by VFS path](PUTRAMFILE.md)
