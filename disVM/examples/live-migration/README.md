# Move a running Dis program

[Русский](README.ru.md) · [Migration reference](../../runtime/MIGRATION.md) · [DisVM RAM upload](../ram-launch/README.md)

The source pauses before a Dis instruction and transfers the original `.dis`
image and the stopped resident's state. The destination prepares a private
continuation in RAM. After the source terminates, the destination resumes at
the captured instruction. The example verifies the return from an already
active call, the original caller's state, and a cyclic record shared by two
frames.

## Run the example

From the repository root, with the packaged runtime and native Limbo compiler:

```sh
python3 disVM/runtime/test_migration_resume.py /path/to/disvm /path/to/limbo-native disVM/upstream/module
```

The example connects two DisVM processes by a delegated TCP stream. It captures
a live array larger than 8 MiB, checks that the receiver stays idle during
preparation, and activates the continuation once. The receiver opens its exact
`.dis` image through its VFS and writes the result to an existing provider file.

- [resume.b](resume.b) supplies the program to transfer.
- [activate.b](activate.b) prepares and commits through `Vfsnative.runargs`.
- [migrate.py](migrate.py) coordinates an existing Linux source via its private debugger socket.

## Move over an existing mount

Give each host one end of the same connected stream as descriptor 3. Run the
receiver first with a persistent listener and the intended slot name.

```sh
disvm --styx-serve-fd 3 --persistent --receive-for-transfer moved.dis -- --native-spawn owner.dis
```

In the source host's working directory, start the program through its ordinary
bidirectional mount and enable capture. The private debugger reports the
source's Dis PID with `list 0`.

```sh
disvm --styx-mount-fd 3 -- --debug /path/to/source.sock --native-spawn --migration-source job.dis
python3 disVM/examples/live-migration/migrate.py --debug /path/to/source.sock --pid 1 --mounted moved.dis
```

The [mounted command](../../runtime/MIGRATION-MOVE.md) keeps the source
transport alive during the receiver's execution. It retains the existing
Styx grants and prepares the destination in RAM before retiring the source.

```sh
python3 disVM/runtime/test_migration_resources.py /path/to/disvm /path/to/limbo-native disVM/upstream/module
```

The test starts two DisVMs and prepares all its connections and files. It
checks shared buffered channels and stable child PIDs with [group.b](group.b), the same cursor, TCP
peer and exported variable with [resources.b](resources.b), and a matching
Styx library interface with [librarymove.b](librarymove.b). The
[capmove.b](capmove.b) scenario resumes a duplex `Terminal.Session`, opens
another handle on its original VFS grant, and updates the same typed integer
accessible through `/.prog/.self/.var` and the adopted `/.vfs` mount. It connects a TCP test peer to the
ordinary Terminal stream. Each scenario runs with the interpreter and with
JIT enabled at source startup.

## Move a waiting program

The [channel example](channelwait.b) parks local SEND, RECV and ALT
operations. It expects two pending sends in the order they joined the same
queue. [nativewait.b](nativewait.b) exercises a socket read with an
outstanding request and a write under backpressure. In both cases the
receiver continues with the original TCP connection.

```sh
python3 disVM/runtime/test_migration_waits.py /path/to/disvm /path/to/limbo-native disVM/upstream/module
```

For two Linux hosts, compile `channelwait.b` as `channelwait.dis` on the
source and [styx-owner.b](../remote-scalar/styx-owner.b) as `owner.dis` on the
destination. Give Limbo the `disVM/upstream/module` and `disVM/module` include
directories. Use the connected descriptors from [the mounted setup](#move-over-an-existing-mount).
From the destination's working directory, prepare the files that let the
restored job deliver messages and report completion.

```sh
touch deliver finish provider-result.txt
disvm --styx-serve-fd 3 --persistent --receive-for-transfer waits.dis -- --native-spawn owner.dis
```

From the source's working directory, start the job with `second`, `deliver`
and `finish` absent.

```sh
disvm --styx-mount-fd 3 -- --debug "$PWD/source.sock" --native-spawn --migration-source channelwait.dis
```

After `waiting job started`, use the debugger to confirm that the last
spawned resident is waiting at SEND. Create `second` in the source directory
and wait for the other sender to reach SEND. Run the existing
[mounted transfer driver](../../runtime/MIGRATION-MOVE.md) with the root Dis
PID and `--mounted waits.dis`. The destination writes `exact local waits`
to `provider-result.txt`. Remove the sample files when done.

## Preserve a FlashVM VFS grant

[playerlink.b](playerlink.b) captures the actual paired player's `.state`
node with `Vfsexport.capture`. It keeps that grant while the source sends
the continuation over a second Styx mount. The receiver opens the same
node through the grant. It writes `same player after transfer` to its
working directory after reading the response from FlashVM.

Run the check with the packaged runtime and player and the native Limbo
compiler. It starts the three processes and connects them over loopback TCP.

```sh
python3 disVM/runtime/test_migration_transport.py /path/to/disvm /path/to/flashvm_styx_player /path/to/limbo-native disVM/upstream/module
```

For a delegated setup, on the receiver reserve `moved.dis` as in the
mounted example above. Give the source descriptor 3 for the player and
descriptor 4 for the receiver. Select the receiver's mount for the move.

```sh
disvm --styx-mount-fd 3 --at /rpc --library-bidir-fd 4 --library-at /transfer \
    --migration-at /transfer -- --debug /path/to/source.sock --native-spawn --migration-source playerlink.dis
```

Compile `playerlink.b` with Limbo using the `disVM/upstream/module` and
`disVM/module` include directories. Create `proceed` and
`provider-result.txt` in the receiver directory. After `mounted primary player ready`,
use the [mounted transfer driver](../../runtime/MIGRATION-MOVE.md) with
the source PID and `--mounted moved.dis`. Remove the two files after the check.

## Keep the open FlashVM terminal

[pairedmove.b](pairedmove.b) uploads the sample SWF and attaches two local
channels. The first echo proves playback is running. The source sends another
view, then waits for a file that exists in the receiver's working directory.
After the move it receives the outstanding reply and exchanges another view
with the same movie. The expected result in the receiving directory is
`same terminal after transfer`.

Build `terminal.swf` with the [paired sample's build instructions](../../../ide/examples/paired-terminal/README.md#build).
Give the compiled SWF as the last argument to the existing test driver. The
driver prepares both connections and runs the scenario with JIT and interpretation.

```sh
python3 disVM/runtime/test_migration_transport.py /path/to/disvm /path/to/flashvm_styx_player /path/to/limbo-native disVM/upstream/module /path/to/terminal.swf
```

For a delegated setup, substitute `pairedmove.dis` for `playerlink.dis` in
the preceding two-mount commands. Place the compiled SWF in the source
working directory. Leave `proceed` and `provider-result.txt` on the receiver.
Run `migrate.py --mounted moved.dis` for the source PID after the program
prints `mounted paired player ready`. The test driver removes its temporary
files and closes all three processes after checking the result.

Run the same terminal scenario through two consecutive moves with the first
receiver acting as the next source. The controller on each earlier host
keeps forwarding the original terminal's traffic.

```sh
python3 disVM/runtime/test_migration_hops.py /path/to/disvm /path/to/flashvm_styx_player \
    /path/to/limbo-native disVM/upstream/module /path/to/terminal.swf
```

## Verify state and interruption

Set `PACKAGE` to the absolute path of the installed `disvm-editor` directory.
Run these checks from the repository root. Each compiles its own Dis examples,
uses temporary working directories and exercises both interpreter and JIT.

```sh
python3 disVM/runtime/test_migration_cases.py "$PACKAGE/disvm" "$PACKAGE/limbo-native" disVM/upstream/module
python3 disVM/runtime/test_migration_disconnect.py "$PACKAGE/disvm" "$PACKAGE/limbo-native" disVM/upstream/module
```

- [handler-move.b](handler-move.b) pauses inside a caught exception handler. The receiver reports `local exception 42` from the saved handler state.
- [filetables.b](filetables.b) uses descriptor 15 for a different file in each process. The receiver reads the next byte from both cursors, then the parent uses its saved child's PID to retire it. It reports `independent descriptor tables`.
- [proxy-move.b](proxy-move.b) keeps two references to a channel returned by a provider. The receiver consumes its existing queued value and exchanges a new one with the same provider. It reports `same provider channel`.

The interruption check first cuts the carrier before the receiver claims
permission. The source can resume at its paused instructions. A second cut
drops the receiver's successful activation acknowledgment. The source remains
paused in `held` and rejects `continue`. See [interrupted transfer](../../runtime/MIGRATION-MOVE.md#interrupted-transfer).

## Choose what runs after disconnect

For a job that should stop 30 seconds after the receiving DisVM notices
the connection close, add this option to the mounted command.

```sh
python3 disVM/examples/live-migration/migrate.py --debug /path/to/source.sock \
    --pid 1 --mounted moved.dis --stop-after-disconnect 30
```

Omit the option for a job that should continue as a local application on the
receiver. Use `0` to request immediate shutdown on disconnect. The receiving
session's upload is released when its VFS and preparation references close.

```sh
python3 disVM/runtime/test_migration_lifecycle.py "$PACKAGE/disvm" "$PACKAGE/limbo-native" disVM/upstream/module
```

[disconnect.b](disconnect.b) starts a worker after it reaches the receiver.
The test cuts TCP after activation and checks that the worker and the
executable remain available for independent operation. It also checks
immediate shutdown, a grace period and normal exit before its deadline.
The [mounted command reference](../../runtime/MIGRATION-MOVE.md#receiver-lifetime-after-disconnect)
describes the timeout and file ownership in detail.

## Move an open DesktopIDE

Build the `disvm-editor` package and keep its corresponding `paired-flashvm`
build directory. The standard build command creates both.

```sh
./build-workspace.sh --backend cmake --projects disvm-editor
PACKAGE="$PWD/out/disvm-editor"
python3 ide/tests/check_desktop_migration.py "$PACKAGE" "$PACKAGE/disvm" "$PWD/build/workspace/paired-flashvm"
```

The check launches the stock DesktopIDE and its original FlashVM player.
It transfers the DisVM job, sends keyboard events to the existing SDL window,
saves the document and closes the desktop. It expects `after-move original`
on the receiver and `original` in the source file. The check runs separate
processes over loopback TCP.

For two hosts, leave FlashVM on the source. Start the receiver from its own
working directory as in [the mounted setup](#move-over-an-existing-mount).
The source DisVM needs a connected descriptor 3 for the local player and
descriptor 4 for the receiver. Run it from the source working directory.

```sh
"$PACKAGE/disvm" --styx-mount-fd 3 --at /rpc --assets "$PACKAGE" --document /move-note.b \
    --library-bidir-fd 4 --library-at /transfer --migration-at /transfer -- \
    --debug "$PWD/source.sock" --native-spawn --migration-source "$PACKAGE/desktop-paired.dis"
```

Open the document before running `migrate.py --mounted moved.dis` for the
root PID. Keep the player and source controller running throughout the move.
Edit and save from the same window, then check the file in the receiver's
workspace. The [paired desktop guide](../../../ide/DESKTOP-PAIRED.md) describes the player and the installed package.

### Move an uploaded desktop with an external player

With the same package and build tree, run the combined scenario.

```sh
python3 ide/tests/check_uploaded_desktop_migration.py "$PACKAGE" "$PACKAGE/disvm" "$PWD/build/workspace/paired-flashvm"
```

The uploader sends `desktop-paired.dis` to the first DisVM's RAM. The first
listener starts it with `--flashvm /screens/editor`, using a separately exported
[FlashVM device](../../runtime/FLASHVM-DEVICE.md). The test freezes the desktop
while its editor waits for named input and transfers it to the final DisVM.
It types and opens Save As in the original SDL window. Success means
`moved-note.b` contains `after-move ` on the final receiver and the same window
acknowledges shutdown. The example uses separate processes, working directories
and loopback TCP connections.

## Use a delegated connection

Start the source with a private debugger endpoint. The working directory and
`.dis` path are those of the source VM.

```sh
disvm --debug /path/to/source.sock --native-spawn --migration-source /path/to/long-running.dis
```

On the destination, give the listener one end of the delegated stream as
descriptor 3. Use your existing Styx listener bootstrap as `owner.dis`.

```sh
disvm --styx-serve-fd 3 --persistent --receive-for-transfer continuation.dis -- --native-spawn owner.dis
```

Build the companion `activate.dis` on the sender. These commands run from the
repository root. On the sender, descriptor 3 is the other end of the stream.

```sh
limbo-native -I "$PWD/disVM/upstream/module" -I "$PWD/disVM/module" \
    -o "$PWD/activate.dis" "$PWD/disVM/examples/live-migration/activate.b"
python3 disVM/examples/live-migration/migrate.py --debug /path/to/source.sock \
    --pid 1 --carrier 3 --activate "$PWD/activate.dis"
```

Use the Dis PID returned by `list 0` on the private debugger. The driver
waits for preparation, then terminates that source and confirms its OS
process has exited before sending commit. The sender stages the snapshot in
an anonymous RAM file. For the sample program, create `provider-result.txt`
in the destination's working directory before starting the listener.

The original code-only workflow is still available under a separate reserved
name. [stage.b](stage.b) shows the plain `Vfsnative.run` preparation.
