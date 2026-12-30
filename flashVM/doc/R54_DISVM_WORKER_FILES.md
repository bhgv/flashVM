# Ordinary files in a paired FlashVM worker (R54)

[Русский](R54_DISVM_WORKER_FILES.ru.md) · [R54 routing contract](AIR_COMPATIBILITY_ROADMAP.md#r54-system-and-multimedia-adapters) · [Mounted filesystem](STYX_RPC_FILESYSTEM.md) · [File channels](FILE_CHANNELS.md)

## Why the same namespace matters

A detached ActionScript `asinc` task has its own VM context and heap. Its file
access must nonetheless use the namespace selected by the connected DisVM.
Otherwise a script that reads a document through the primary movie and then
processes that document in a task may accidentally open a different file on
the machine running FlashVM.

Previously the paired worker installed the explicit `vfs` and `os` aliases,
but did not install the ordinary exclusive filesystem mount. The worker now
mounts the same attached session at `/` before invoking the script entry.
It installs `fs` in the worker context and uses the existing file `Channel`
adapter. The host chooses the session; a script cannot unmount the root and
fall back to the terminal's local disk.

## How to use it

In a paired AS2 project, export the following function as a detached task
and call it with the path granted by DisVM. The file must already exist and
be readable in the attached namespace.

```actionscript
asinc function readFirstByte(path) {
    var file = fs.open(path, "r");
    var bytes = file.read(1);
    file.close();
    if (bytes.length == 1) {
        return bytes[0];
    }
    return -1;
}
```

The `path` argument is a string in the managed namespace. `fs.open` acquires
an exact Styx fid with the requested access, and `read(1)` returns a dense
Array of zero or one bytes. EOF returns an empty Array. Close explicitly
to release the file; GC also releases abandoned fids through the native
deferred close. The AS2 compiler treats `fs` like `os` and `vfs`: a worker-provided
interface, not a serializable captured global. Other free user names are
still captured normally. The task result is a number that can be copied
to the owning movie without sharing a handle or managed memory. For an example of
polling a real task result see [paired file worker](../../lib/styxrpc/tests/flashvm/asinc-vfs_pair.as).

The ordinary mounted `fs`/file-channel paths are rooted in the attached
tree. They do not inherit the mutable current directory stored in the
worker's separate `os`/`vfs` alias. Use an absolute namespace path when
mixing those interfaces; use `os.cd` only with its own relative operations.

## Stop, failure and ownership

The host's exclusive mount table remains owner-local. The paired worker
shares the already attached client selected by its playback owner, not the
owner's FlashVM objects. File callbacks retain the exact open fid and the
native worker's stop binding. If a local queue or native owner retains a file
Channel after that worker exits, the binding is retired: later I/O fails,
and releasing the handle still closes the exact fid. The file cannot keep
a destroyed worker alive or silently access a local path. Open, stat, read, write and directory enumeration
use the SDK's cancellable request operations. A stop request flushes a
pending Styx operation; a failed write may have been partly acknowledged and
is never replayed automatically. `fs` maps an unavailable path to
[`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49), cancellation/transport failure to [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) and unsupported
file modes to [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48). The interpreter may report these as script
errors. Do not retry a write with unknown outcome without checking the provider.

As before, this mount supports existing ordinary files using `r`, `wo`,
`rwo` or `rw`; creating and removing files uses the already provided
`os`/`vfs` operations. It does not expose a parallel device protocol,
nor bypass any policy of the attached resource provider. Native
hardware drivers and unfinished AIR APIs are not implemented by this change.

## Test

The source-only [worker test](../tests/styxrpc/worker-files.c) starts a separate
native Styx server, launches an actual paired worker using the existing
[setup](../src/styxrpc/worker_vfs.c), and checks a conflicting native file,
`fs.stat`, paged `fs.list`, reading and writing, file Channel, refusal of
unmounting the root, retirement of a retained file Channel, cancellation of a deferred read and post-cancel reuse
of the session. The [paired AS2/DisVM test](../../lib/styxrpc/tests/flashvm/asinc-vfs_worker.as)
checks the same ordinary `fs` read against a real DisVM union mount that
changes during native VFS I/O, in both execution modes over a local socket
and TCP loopback.

With a configured Unix host build of FlashVM with StyxRPC and tests enabled:

```sh
cmake --build . --target flashvm_tests_styxrpc_worker_files
ctest -R '^flashvm_tests_styxrpc_worker_files$' --output-on-failure
```

Related implementation: [attached file adapter](../src/styxrpc/filesystem.c),
[worker binding](../src/styxrpc/filesystem_worker.h),
[SDK read with cancellation](../../lib/styxrpc/include/styxrpc/vfs_client.h).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
