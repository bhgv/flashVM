# Mounted VFS in AS2 tasks

[Русский](ASINC_VFS.ru.md) · [AS2 task guide](ASINC_TASK.md) ·
[File methods](STYX_RPC_OS.md) · [Paired player](STYX_RPC_PLAYER.md)

In the paired player, an AS2 `asinc` function and an `Async.run` worker
can use `vfs` and `os`. Both names refer to one object created in the
worker's own context. Its current directory starts at `/`. Changing it
leaves the film's current directory and other tasks' directories intact.

`open`, `opendir`, `attr`, `mkdir`, `rm`, `cd` and `pwd` use the
same mounted ordinary namespace as the film. The usual file and
directory handles close explicitly or at worker teardown. Paths are
resolved through libstyxrpc, with the same service-name filtering. A
task can read and write files on the peer. For example:

```actionscript
asinc function firstByte(path) {
    var file = vfs.open(path);
    var bytes = file.read(1);
    var closed = file.close();
    return bytes[0];
}
```

The task runs on a separate OS thread. The movie can advance and serve
control requests while the task waits for file I/O. For `file.read(count)`
and `file.write(bytes)`,
[`cancel()`](ASINC_CANCEL.md) sends `Tflush` for an outstanding data
request and closes the exact file fid if cancellation wins. The task
publishes failed completion. The paired DisVM server defers transfers
on interruptible providers, including positioned
Limbo callback files, so it can process the flush and unrelated fids
while the callback waits. A confirmed write prefix remains in effect,
and an outstanding fragment may already have changed the file. The player
retains the connection through task teardown.

For a dedicated event node, use [`file.readEvent()`](STYX_RPC_FILE_READEVENT.md)
in a worker. It waits for one event byte without the ordinary data deadline,
advances the offset by one on success, returns undefined at EOF, and closes
the exact fid on cancellation. It requires a watchable node; it does not
retry ordinary files with a polling loop.

The same stop flag reaches ordinary path walks, `open`, `opendir`, `cd`,
`attr`, `stat`, `file.len()`, and end-relative seek. It also reaches
`dir.next_file()`, exclusive creation with `open(path, "wx")`, `mkdir`
and `rm`. An interrupted directory read closes that cursor. A stopped
mutation that was already sent may have changed the peer's tree. Its
outcome is reported as uncertain and the client does not replay it.
See the [SDK VFS control contract](../../lib/styxrpc/VFS_CONTROL.md).

A worker can call [`vfs.exec`](STYX_VFS_EXEC.md) to submit a byte array to a
peer executable node. The call uses its own fid for the copied argument
and reply. A stopped task can leave an invocation at the peer once the
last request fragment was sent. The client retires the fid and never
replays the call.

When the pair negotiates named channels, `vfs.chan(path)` and
`os.chan(path)` open independent enrollments. `cancel()` can flush the
service walk, open or enrollment write. A failed enrollment retires its
fid. If the provider accepted the write, the name can remain visible until
that fid closes or while other participants still hold it.
`send(value)` and `recv()` can wait while the movie advances. When a
rendezvous races cancellation the peer may already have accepted the value.
The task can exchange snapshots and reference descriptors.
[SDK enrollment API](../../lib/styxrpc/reference/named_open_until.md).

A task can `recv()` a [remote module Int32 reference](../../lib/styxrpc/reference/module_refs.md).
Its first access opens the original export and checks the complete Qid.
`cancel()` interrupts open, verification, read or assignment. A submitted
write can remain visible at the owner. To inspect it, open the original
reference in a fresh task and read the current value. Local FlashVM
exports are accessed by the movie thread.
[Runnable FlashVM and DisVM example](../../lib/styxrpc/examples/disvm/INT32_REFERENCES.md).

When `recv()` returns a shared cell, the task can cancel while attaching
to its descriptor or while reading or assigning through the reference.
Each access uses a temporary operation fid. Cancellation retires that
fid, leaving the retained cell lease intact. An assignment already
accepted by the peer can remain visible after cancellation.
The `--cancel-cell-setup` [paired test](../../lib/styxrpc/tests/flashvm/mixed_pair.py)
holds the attach, read length, read body, write header and write body
acknowledgements in turn. Limbo keeps the original lease and observes
the replacement made by the recovery task.
[Cell protocol](../../lib/styxrpc/reference/named_cell.md).

A worker can also open a published `.dis` image for reading and use
`load()` to get a proxy in its own context. Closing the original handle
leaves the proxy's own fid available for direct method calls. The proxy
stays bound to that publication. Withdrawal makes it fail even if the
same VFS name is reused. The stock player assigns each active task a
distinct reverse PID and argument bus. A task can call scoped methods,
lend a [local typed queue](ASINC_LOCAL_CHANNEL.md) as an argument and
use a channel returned by DisVM through that task's proxy. Both directions
use the paired Styx session. The movie receives a primitive result through
`poll()`.

In a [live Dis session](STYX_RPC_LIVE_DIS.md), `cancel()` stops pending
image loads and method calls during setup and exchange. The task closes the exact function fid,
and checked scoped Dis code can unwind from a local channel wait.
Use [`os.unload(proxy)`](STYX_RPC_UNLOAD.md) to release a checked proxy
inside its task.

Loading a child SWF, publishing nodes or modules and controlling playback
use the movie's context.
A standalone context using [`fvm_async_install`](../include/flashvm/async.h#L15) alone has no mounted
worker VFS.

With the standard [pair test command](../../disVM/runtime/STYX-CHANNEL.md),
choose `--asinc-vfs`, optionally with `--tcp` and `--jit`. The Limbo
provider leaves the read pending until the film advances two more frames,
then prepends a union branch before replying. The write reaches that branch.
The test also checks hidden service names and independent cwd.
[Worker fixture](../../lib/styxrpc/tests/flashvm/asinc-vfs_worker.as) ·
[Limbo driver](../../lib/styxrpc/tests/flashvm/asinc-vfs_pair.b).
Use `--cancel-vfs-read` to verify confirmed-prefix cancellation on one
callback file while another read is pending. The
[Limbo driver](../../lib/styxrpc/tests/flashvm/cancel-vfs-read_pair.b)
checks that the cancelled ticket refuses a late reply and that a fresh
open can read the same file. The pair also shuts down with a read still
pending. Use `--cancel-vfs-write` for a short acknowledged write followed
by a cancelled suffix, an independent read, a new open and disconnect
with a write pending. Run with `--jit` or `--tcp` to exercise those modes.
[Write fixture](../../lib/styxrpc/tests/flashvm/cancel-vfs-write_pair.b).

Choose `--cancel-vfs-control` to hold original replies from the live DisVM
tree for file creation, a directory read, removal, a metadata query and
a file open. The movie checks an independent read before each cancel and
reopens the directory afterward. Limbo confirms that the unacknowledged
create and remove had already changed its tree.
[AS2 fixture](../../lib/styxrpc/tests/flashvm/cancel-vfs-control_pair.as) ·
[Limbo driver](../../lib/styxrpc/tests/flashvm/cancel-vfs-control_pair.b).

The `--asinc-chan` profile checks echo, cancellation of unmatched send
and receive, exact name removal and disconnect with a task still pending.
Use `ide/tests/check_flash_peers.py --asinc-only` for two FlashVMs. Add
`--runtime` and `--limbo` to compile the Dis provider and check the worker
proxy in interpreter and JIT modes over TCP. The
[AS worker](../tests/styxrpc/peer-asinc-load-worker.as) closes the source
handle before calling `next`. The
[film](../tests/styxrpc/peer-asinc-load-caller.as) checks a value of `42`
and a remote rejection from another task. The
[scoped worker](../tests/styxrpc/peer-asinc-scope-worker.as) lends its
queue to the [Limbo export](../../lib/styxrpc/tests/flashvm/asinc-scope_owner.b),
then reads and closes the returned Dis channel. The film runs two such
calls concurrently and verifies both results.

## Export helpers in the worker

The paired player registers these helpers in detached tasks. An IDE export
task can prepare binary output before opening its destination file.

| Call | Input and result |
| --- | --- |
| `vfs.hexBytes(bytes)` | Takes a dense array of byte values from 0 to 255, up to 4 MiB. Returns a lowercase hexadecimal string with two digits per byte. |
| `vfs.compressSWF(parts)` | Takes consecutive parts of an uncompressed FWS movie with its eight-byte header in the first part. Checks the declared length and returns consecutive CWS parts suitable for file writes. |

Invalid input, a compression error or an allocation failure ends the call
with an error. For example, `vfs.hexBytes([0, 255])` returns `"00ff"`.
The [SVG export task](../../ide/as2/desktop-paired-svg-export.as) uses
the paired DisVM scene linker and writes the returned CWS. [Implementation](../src/styxrpc/worker_bytes.inc)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_async_install` | function | [include/flashvm/async.h:15](../include/flashvm/async.h#L15) |
<!-- source-links:end -->
