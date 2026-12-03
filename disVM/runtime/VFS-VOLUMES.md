# DisVM filesystem volumes

[Русский](VFS-VOLUMES.ru.md) · [Native file operations](FILESYSTEM.md) · [Paired IDE](../../ide/DESKTOP-PAIRED.md)

On Linux64, DisVM can mount a host file or local Git repository before
starting a guest. Each mount creates a directory in the guest namespace.
The destination does not need a corresponding host directory.

| Option | Source | Guest access |
| --- | --- | --- |
| `--mount-archive FILE /PATH` | ZIP, TAR, gzip-compressed TAR, ISO9660 | Read-only |
| `--mount-git REPO REF /PATH` | Local worktree or bare repository and a ref, commit or tree | Read-only at the selected revision |
| `--mount-sqlite DB /PATH` | DisVM filesystem database, created if the selected database is empty or absent | Read and write |
| `--mount-sqlite-ro DB /PATH` | Existing DisVM filesystem database or SQLite Archive (SQLar) | Read-only |

```sh
disvm --mount-archive ./assets.tar.gz /assets \
      --mount-git ./project HEAD /project \
      --mount-sqlite ./state.sqlite /state \
      ./main.dis
```

All options can be repeated. Relative source paths use the host working
directory at launch. A failed mount stops startup and reports the source
and destination. The guest uses `Sys.open`, `Sys.read`, `Sys.seek`,
`Sys.stat`, `Sys.dirread` and `Sys.chdir` as usual. To unmount a volume,
use `Sys.unmount(nil, "/assets")`. An open file keeps its volume reference
until its descriptor closes. Precompiled `.dis` modules can be loaded by
their mounted paths.

## Archive and Git behavior

Archives use libarchive 3 (`libarchive.so.13` on common Linux distributions).
DisVM indexes names and metadata at mount and decodes file data on demand.
A backwards seek can replay compressed data. Opening a TAR.GZ member may
also replay preceding members. ZIP is convenient for packages containing
many independently opened resources. ISO9660 images can carry Joliet and
Rock Ridge names.

Git uses libgit2 1.x. A mount resolves the revision once and reads file data
from the local object database, including packed objects. Moving a branch
or editing the worktree leaves the mounted revision intact. Keep the
repository and the selected objects available while using the mount.

The drivers expose ordinary files and directories. Archive links and special
entries, Git symlinks and submodules are omitted. Unsafe or ambiguous archive
paths cause the mount to fail. Keep the archive file unchanged while mounted.

## SQLite

`--mount-sqlite` initializes an empty database with the DisVM filesystem schema
(application ID `DVMF`, schema version 1). Existing unrelated databases are
refused. A writable mount supports file creation, exclusive creation,
truncation, writing at an offset and removal of files or empty directories.
SQLite commits each write call. A write beyond the current end fills the gap
with zero bytes. A descriptor for a removed SQLite node cannot access a
replacement under the same name.

```limbo
directory := sys->create("/state/frames", Sys->OREAD, Sys->DMDIR | 8r777);
file := sys->create("/state/frames/current", Sys->OWRITE, 8r666);
if (file != nil)
    sys->fprint(file, "42\n");
```

`--mount-sqlite-ro` also mounts a database with a standard `sqlar` table.
The driver reads both stored and zlib-compressed members. Keep a SQLar
bundle unchanged while it is mounted.

## IDE assets in an archive

From an installed package, put the SWF and its assets at the archive root.

```sh
cd out/disvm-editor
zip -r ../ide-assets.zip desktop-view.swf ./*.dis fonts shell tutorials
./run-desktop-ide.sh --assets ../ide-assets.zip --document /path/to/project/main.b
```

The launcher accepts `--assets` through `./8.sh` as well. The DisVM bootstrap
and player start from the installed package. The selected asset file is
mounted at `/ide-assets` for SWF upload, module imports and font reads
through the existing Styx connection. `--assets` also accepts a directory.
