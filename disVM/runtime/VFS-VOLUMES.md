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

## Mount from Inferno sh

The installed shell in DisVM and the IDE includes the `mount` command.
Its mounts belong to that shell's namespace and are visible to commands it
runs. Source and target paths are resolved in that namespace. The target
directory can be created virtually by the mount.

```sh
mount guide.zip /guide
cat /guide/README.md
mount -t sqlite settings.sqlite /settings
echo 42 > /settings/current
mount -u /settings
mount -t sqlite-ro /guide/help.sqlar /help
```

`mount SOURCE TARGET` mounts a directory or a seekable archive for reading.
A subdirectory or archive file inside another mount can be used as the source.
`mount -t sqlite` opens or creates a native file in the shell's namespace.
`mount -t sqlite-ro` also accepts an immutable database image inside a
mounted filesystem. Close the database before packaging it and switch it
out of WAL mode so that the image contains all committed data.
`mount -u TARGET` removes the mount from the shell namespace.
[Limbo API](../module/VFSNATIVE-MOUNTVOLUME.md)

## Archive and Git behavior

Archives use [bundled libarchive](../../external/README.md).
DisVM indexes names and metadata at mount and decodes file data on demand.
A backwards seek can replay compressed data. Opening a TAR.GZ member may
also replay preceding members. ZIP is convenient for packages containing
many independently opened resources. ISO9660 images can carry Joliet and
Rock Ridge names.

Git uses the bundled libgit2. A mount resolves the revision once and reads file data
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

## IDE assets in archives

The installer puts themed help ZIPs in `out/desktop-ide/help/`.
The standard launcher and the paired DisVM entry discover the package
beside `desktop-paired.dis` and mount it at `/ide-assets`. DisVM also reads
`help/mounts.tsv` from that package. Each row has a mount point relative
to `/ide-assets` and the package-relative image path, separated by a tab.

```text
/help	help/catalog.zip
/help/text	help/text.zip
```

The mount driver detects archives and read-only SQLite images by their contents.
For example, the Russian TextFormat article is visible at
`/ide-assets/help/text/reference/avm1/ru/TextFormat.md`. Its diagram is at
`/ide-assets/help/text/images/text-format.svg`. The tutorial volumes follow
the sections in the IDE's Tutorials window.

The whole package can also be one companion image. Create the image next to
the bootstrap. DisVM looks for `ide-assets` first, then `ide-assets.zip`,
`ide-assets.tar`, `ide-assets.tar.gz`, `ide-assets.iso`,
`ide-assets.sqlite` and `ide-assets.sqlar`. The entry `ide-assets`
can be either a directory or a supported image.

```sh
cd out/desktop-ide
zip -r ide-assets.zip desktop-view.swf ./*.dis fonts shell help
./run-desktop-ide.sh --document /path/to/project/main.b
```

DisVM opens the inner help volumes inside the outer image. Each visible
article and illustration is an ordinary read-only VFS file.
