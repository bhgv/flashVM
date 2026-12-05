# Run an uploaded Dis program on another machine

[Русский](README.ru.md) · [Styx launch commands](../../runtime/TERMINAL-LAUNCH-CLI.md) · [Vfsctl.run](../../runtime/VFS-RUN.md)

Use an existing delegated, bidirectional DisVM Styx connection to a machine
with available CPU, RAM or a resource that your local namespace lacks. The
owner reserves an image name and the caller sends a compiled `.dis` file.
The owner's DisVM holds the image in RAM and runs it in a new local Dis
process. Host resources and library mounts configured on the owner remain
available to the program. The caller context is imported by the usual
persistent Styx launch.

## Upload and run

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
