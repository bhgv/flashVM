# Upload a program, library or data file to DisVM

[Русский](README.ru.md) · [Styx launch commands](../../runtime/TERMINAL-LAUNCH-CLI.md) · [Vfsctl.run](../../runtime/VFS-RUN.md)

Use a persistent Styx session to place files in the receiving DisVM's RAM.
An ordinary file belongs to its [RAM filesystem](RAM-FILES.md), where Limbo
can link a `.dis` library with the usual `load` instruction. A program
submitted through a reserved launch slot has its own VFS launch route.

## Upload a library or data file

On the receiver, mount a RAM directory at `/ram`. Descriptor 3 is the
connected end of the delegated Styx stream. `owner.dis` is the receiver's
configured default image.

```sh
disvm --styx-serve-fd 3 --persistent --receive-files /ram -- --native-spawn owner.dis
```

On the sender, build the library with the matching native compiler,
then send it before starting the local `caller.dis`. Descriptor 3 is the
other end of the same stream.

```sh
limbo-native -I disVM/upstream/module -I disVM/module -I disVM/examples/ram-launch \
    -o sample.dis disVM/examples/ram-launch/ram-library.b
disvm --styx-mount-fd 3 --upload-file ./sample.dis sample.dis -- --native-spawn caller.dis
```

The receiver opens `/ram/sample.dis`, and the default client mount exposes
the same bytes at `/peer/files/sample.dis`. On the receiver include
[`ram-library.m`](ram-library.m) and use the standard Limbo linker.

```limbo
library := load RamLibrary "/ram/sample.dis";
answer := library->answer(2);
```

The export reads the receiver's `/provider-only.txt` containing `40` and
returns `42`. Loading the library leaves its `init` untouched.
The [verification program](use-ram-files.b) checks this and reads the
other files through normal VFS descriptors.

From an already mounted shell the sender can add another file with
[`styxput -f /peer ./data.bin data.bin`](STYXPUT.md). Limbo provides
[`Styxupload.putramfile`](PUTRAMFILE.md) and [`Styxupload.putram`](PUTRAM.md).
The [C example](upload.c) calls [`styxfileupload`](STYXFILEUPLOAD.md).

Run the complete scenario from the repository root with the packaged runtime
and native Limbo compiler. It verifies the receiver's ordinary `load`, a
binary file over 9 MiB, a zero-byte file and retry after closing an incomplete
writer. It checks the receiving host directory and closes the session in each
execution mode.

```sh
python3 disVM/examples/ram-launch/check_files.py /path/to/disvm /path/to/limbo-native
```

## Upload and run

Use an existing delegated, bidirectional DisVM Styx connection to a machine
with available CPU, RAM or a resource that your local namespace lacks. The
owner reserves an image name and the caller sends a compiled `.dis` file.
The owner's DisVM holds the image in RAM and runs it in a new local Dis
process. Host resources and library mounts configured on the owner remain
available to the program. The caller context is imported by the usual
persistent Styx launch.

The following commands assume the transport has already given each DisVM
process a connected socket as FD 3. The owner must trust that connection.

On the owner, reserve `job.dis` on a persistent service:

```sh
disvm --styx-serve-fd 3 --persistent --receive-as job.dis -- --native-spawn owner.dis
```

`owner.dis` is the service's configured default image. Sender and owner
may use different working directories. On the caller, transfer its copy
of `job.dis` before starting the local `caller.dis`:

```sh
disvm --styx-mount-fd 3 --upload ./job.dis job.dis -- --native-spawn caller.dis
```

In `caller.dis`, load `Vfsctl`, call `init()`, then run the ordinary
mounted path:

```limbo
vfs := load Vfsctl Vfsctl->PATH;
vfs->init();
status := vfs->run("/peer/programs/job.dis");
```

The client mount exposes the uploaded bytes at `/peer/programs/job.dis`.
The started process can read its image at `/programs/job.dis` in its own VFS.
A status of `1` on this route means the owner confirmed successful completion.

In an already mounted Inferno `sh` session, use [`styxput -r /peer ./job.dis job.dis`](STYXPUT.md). From Limbo, use [`Styxupload.putfile`](PUTFILE.md) and [`Styxupload.run`](RUN.md). Native hosts use [`styxdisupload`](STYXDISUPLOAD.md) on an attached connection. [C example](upload.c) · [API overview](API.md)

## Lifetime and transfer

Reserve slots with `--receive-as` on a persistent `--styx-serve-fd` session. The 16-slot count includes `--execute-as` entries.

A slot stores one complete image per connection. The sender streams in chunks and the receiver grows its buffer as data arrives. The transfer extent is governed by available memory and the receiver’s address space. The Dis parser accepts executable images up to 2,147,483,647 bytes. Larger uploads are readable via VFS and their launch requests fail. See the [transfer protocol](PROTOCOL.md).

## Example files

[`caller.b`](caller.b) launches an uploaded image and checks that an
interrupted upload can be retried. [`job.b`](job.b) reads its own image
through VFS and updates a file in the owner's namespace.
[`check.py`](check.py) compiles both programs in a temporary directory,
connects two real DisVM processes over loopback TCP and checks C upload,
the Limbo API and Inferno `sh` in the interpreter and JIT. The large
fixture includes a valid initialized string of 9 MiB. The running program
checks the length and final character. Run the test with the path to the
packaged DisVM binary followed by the path to the Limbo compiler.
