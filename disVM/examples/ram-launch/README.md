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

## Lifetime and transfer

`--receive-as` is available on persistent `--styx-serve-fd` sessions. The
owner reserves the maximum number of extra images jointly with
`--execute-as` (16). Each image must be smaller than 8 MiB. A slot accepts
one complete image per connection. That image remains readable and
launchable until the session ends.

The implementation uses ordinary Styx walk, open, write and clunk. Open
`programs/.upload.NAME.dis` for writing. The first write is a four-byte
big-endian image length at offset 0. Write the image contiguously from offset
4. Until the complete image is present, reading or launching the reserved
image fails. Closing an incomplete upload discards it and frees the slot
for another attempt. The caller does not replay a write whose result is
uncertain. The usual Dis loader checks the uploaded bytes when the image
is started. [Sender](../../runtime/terminal_launch/mount_upload.inc) ·
[Receiver](../../native/terminal/unibus_server_upload.inc)

## Example files

[`caller.b`](caller.b) launches an uploaded image and checks that an
interrupted upload can be retried. [`job.b`](job.b) reads its own image
through VFS and updates a file in the owner's namespace.
[`check.py`](check.py) compiles both programs in a temporary directory,
connects two real DisVM processes over loopback TCP and verifies both
interpreter and JIT runs. Run it with the path to the DisVM binary followed
by the path to the Limbo compiler.
