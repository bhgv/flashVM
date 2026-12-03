# Vfsnative.mountvolume

[Русский](VFSNATIVE-MOUNTVOLUME.ru.md) · [Volumes and sh examples](../runtime/VFS-VOLUMES.md)

```limbo
include "vfsnative.m";
mountvolume: fn(source, target: string, kind: int): int;
```

Load `Vfsnative` from `Vfsnative->PATH`. `source` selects a file in
the caller's namespace. `target` selects the virtual directory at which
to install the mount. Relative paths use the caller's working directory.

| Kind | Source | Mounted access |
| --- | --- | --- |
| 0 | Seekable ZIP, TAR, TAR.GZ or ISO9660 file | Read-only |
| 1 | Existing or new SQLite file backed by a native directory | Read and write |
| 2 | Native SQLite file or standalone SQLite image from a mounted provider | Read-only |

Returns 0 on success or -1 with a message in `%r`. The selection and
commit use the same namespace revision. A stale selection fails without
switching to a new source. Opening and indexing can block outside managed
execution. The mount retains its source until the last reference closes.
A SQLite image inside another volume must contain its complete database
state in one file. Use `Sys.unmount(nil, target)` to remove the mount.

```limbo
vfs := load Vfsnative Vfsnative->PATH;
if (vfs != nil && vfs->mountvolume("guide.zip", "/guide", 0) == 0) {
    file := sys->open("/guide/README.md", Sys->OREAD);
}
```
