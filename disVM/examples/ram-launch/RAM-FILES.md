# RAM files on a DisVM Styx session

[Русский](RAM-FILES.ru.md) · [Tutorial](README.md#upload-a-library-or-data-file) · [API](API.md)

The receiving DisVM mounts an empty native directory with `--receive-files /PATH`.
It serves the same files at `files/NAME` on the delegated Styx connection.
Any regular file, including an empty one, can be stored there. The receiving
VM uses its ordinary VFS operations to list the directory, open files and
read their bytes or seek. Files ending in `.dis` grant read and execute mode
in the receiver's VFS, so standard Limbo `load` can link their exports.
Upload alone leaves the image unparsed and creates no Dis resident.
The usual image parser and module interface checks apply at `load`.

| Option | Placement and effect |
| --- | --- |
| `--receive-files /PATH` | On `disvm --styx-serve-fd FD --persistent`, before program options. `/PATH` is the receiving VM's absolute VFS mountpoint. The host supplies the connected descriptor. |
| `--upload-file LOCAL_FILE NAME` | On the bidirectional `disvm --styx-mount-fd FD`, before `--` and before any document or library options. `LOCAL_FILE` is the sender's regular file. It is streamed to `NAME` before the local bootstrap runs. |

The sender chooses a new basename with up to 255 UTF-8 bytes under this
directory. A writer holds its name until publication or clunk. Other writers
cannot replace a name already reserved or published. A read or list sees a file
only after the last write succeeds. Closing an incomplete writer frees the name
and its bytes. The session keeps the files in RAM for as long as it serves the
directory. Native providers and already-open local handles pin the bytes until
they retire. The filesystem contains no host paths for the uploaded files.

## DisVM file upload framing

Open `files/.upload` write-only on the receiver's native Styx session. Use
one open fid per file and ordinary Styx write offsets.

| Offset | Payload |
| --- | --- |
| 0 | One write with eight unsigned big-endian size bytes, two big-endian basename-length bytes and exactly that many UTF-8 basename bytes |
| Header width onward | Contiguous raw bytes of the declared extent |

The name occupies one component. The reserved names are `.`, `..` and
`.upload`. Separators and control bytes are invalid. An empty file commits
on the header write. For other files each transfer advances by its confirmed
write count. The declared length and header must fit a signed 64-bit Styx
offset, and the length must fit the receiving address space. Allocation
grows with the received prefix, subject to available memory. Use a fresh fid
for an incomplete or refused transfer. If the final result is uncertain,
inspect the published file before retrying.

[Native ingress](../../native/terminal/unibus_ram_upload.inc) · [RAM provider](../../native/vfs/ram_files.c) · [Runnable program slots](PROTOCOL.md)
