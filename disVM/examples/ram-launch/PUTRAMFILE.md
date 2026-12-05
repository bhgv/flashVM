# Styxupload.putramfile

[Русский](PUTRAMFILE.ru.md) · [API](API.md)

```limbo
include "sys.m";
include "styxupload.m";

putramfile: fn(mount, name, path: string): int;
```

Load `styxupload.dis` on the sending DisVM. `mount` is its absolute Styx
mountpoint, `name` a new UTF-8 basename in the peer's RAM directory, and
`path` the local VFS file to send. The function opens the file, measures its
byte count on that descriptor and streams the same descriptor through
[`putram`](PUTRAM.md). A directory or an unavailable input returns `0`.
The result `1` confirms publication and `-1` reports an unconfirmed write.
The function may block on local and remote I/O and owns both descriptors
until return.

```limbo
status := upload->putramfile("/peer", "table.bin", "/input/table.bin");
```

[Implementation](../../limbo/styxupload.b) · [Receiver setup](RAM-FILES.md)
