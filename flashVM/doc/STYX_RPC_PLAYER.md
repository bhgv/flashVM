# Native paired Styx player


[Keyboard, mouse and touch through DisVM](STYX_RPC_PLAYER_INPUT.md).
[Русский](STYX_RPC_PLAYER.ru.md) · [Playback protocol](STYX_RPC_MODULES.md) · [File and module APIs](STYX_RPC.md)

Explicit DisVM media grants: [SWF event, progressive and timeline audio output](STYX_RPC_PLAYER_AUDIO.md), [microphone](STYX_RPC_PLAYER_MICROPHONE.md), [camera](STYX_RPC_PLAYER_CAMERA.md). No local device fallback. `--audioqueue PATH RATE CHANNELS` also enables the retained root timeline PCM import policy.

The `flashvm_styx_player` executable runs a paired FlashVM owner with a monotonic frame clock. It accepts a connected full-duplex stream on an inherited descriptor at least 3 or opens an explicit TCP endpoint. The executable logs ActionScript `trace` to standard output. Build it with the installed hosted Styx and libstyxrpc SDK.

```sh
cmake -S flashVM -B build/flash -DFVM_ENABLE_STYXRPC=ON -DCMAKE_PREFIX_PATH=/path/to/sdk
cmake --build build/flash --target flashvm_styx_player
```

<a id="mesh-renderer"></a>

## Checking the IDE 3D driver

Running `./8.sh` starts AS3 with automatic renderer selection. Run `./8.sh --list-renderers` or `flashvm_styx_player --list-renderers` to check the installed player without starting DisVM. Update the player and launcher together.

| Launch option | Result |
| --- | --- |
| `--renderer auto` | Verified hardware GLES3 when available, otherwise CPU |
| `--renderer cpu` | FlashVM reference path without probing EGL |
| `--renderer gles3` | Requires hardware GLES3. If unavailable, the player exits before opening a listener |
| `--renderer gles3-software` | Also allow a software GLES driver such as Mesa llvmpipe for diagnostics |

Run `./8.sh --renderer auto`, open **Files → 3D Viewer**, load a model, drag with the left button and close the IDE. With an explicit policy, the player prints a `FlashVM mesh` line to stderr if the last movie allocated a mesh device. Compare `gles_draws` and `cpu_draws`. Both counts include thumbnails. A software GLES driver can produce nonzero `gles_draws` with `hardware=0`. These counts measure mesh passes. The SDL desktop compositor still reads back pixels.

The player applies the policy to each new movie. When attaching via `--socket`, configure the existing daemon at startup. The launcher rejects attempts to change the policy at connection time. The [paired test](../../ide/tests/check_as3_file_dialog.py) checks local pair mode with `--launcher` on a ModelIO build.

## Connecting

## Start the two owners

Create a connected socket pair in your process supervisor and pass one end to each command below. The numbers are the inherited descriptors in the respective processes. The supervisor closes its copies after spawning.

```sh
flashvm_styx_player --fd 3 --no-jit
disvm --styx-mount-fd 4 --at /flash -- \
    --native-spawn --no-jit controller.dis
```

The Dis program `controller.dis` controls FlashVM through `/flash/.upload` and `/flash/.state`. FlashVM resolves ordinary paths in the running Dis program’s VFS from its namespace root. Bindings and their order are consulted at each new lookup. Use the DisVM working directory at launch as the initial namespace root and change bindings in DisVM as needed. Ordinary access and writes use the effective permissions of the chosen provider.

The controller sends the startup SWF length as four big-endian bytes followed by the SWF. It writes `start` to `/flash/.state` once to begin. Frame scheduling uses the uploaded header rate, or 12 frames per second when the header rate is zero. The player waits for the next frame or incoming Styx work. `pause` stops frame advances while leaving control files reachable, and `restart` starts again from the uploaded bytes. [Paired debugging](STYX_RPC_DEBUG.md) uses the same `.state` file. Either VM can select `--jit` if its host build supports it.

If a frame fails, the player prints its numeric [`FVM_Result`](../include/flashvm/flashvm.h#L42) to stderr.
The paired session still serves `.state`, which reports `state=failed`
and `last_result`. The controller can upload and start another SWF on
the same session. See [`fvm_styxrpc_playback_tick`](../include/flashvm/styxrpc_playback.h#L49) for the state transition.

The player starts headless by default. Build the raster backend and the
stock SDL2 frontend to use a window. For example, from the repository root:

```sh
cmake -S flashVM -B build/flash-window \
  -DFVM_ENABLE_STYXRPC=ON -DFVM_BUILD_DESKTOP_FRONTEND=ON \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DCMAKE_PREFIX_PATH=/path/to/sdk
cmake --build build/flash-window --target flashvm_styx_player
```

Pass `--window` on launch. The window opens after upload and sends native
keyboard and mouse events to the SWF's ordinary input handlers by default. Use [selectable input routes](STYX_RPC_PLAYER_INPUT.md#select-the-input-route) for DisVM input, including a [delegated terminal provider](STYX_RPC_TERMINAL_INPUT.md). Presentation
continues while the timeline is paused, so methods called from DisVM can
still update the scene. Closing the window ends the session.
Pass `--capture frame.ppm` on a raster-enabled build to save the final frame
on normal shutdown, with or without a window.

Movies that forward input to another owner can opt in to the
[window input FIFO](STYX_RPC_HOST_INPUT.md) with `hostInput.enable()`.

The attached DisVM file namespace is mounted as the movie's filesystem root.
Applications can prepare their resources before starting the movie.
[DesktopIDE startup](../../ide/DESKTOP-PAIRED.md)

## ActionScript session

Uploaded movies receive their attached session as `vfs`. For example,
`vfs.read("project.txt", 0, 32)` returns a status and a byte array.
`vfs.readText("project.txt", 262144)` returns a pair with a status and a complete
UTF-8 string read through one fid. The limit is in bytes and must be between
1 and 262144. Status 0 includes the text, including an empty string for an empty
file. Status 1 means an unavailable path. Status 2 means an incomplete read or
invalid text. In an `asinc` worker, `readText` can be cancelled during lookup,
open and read. [VFS implementation](../src/styxrpc/session_vfs.c)
[`new Channel()`](ACTIONSCRIPT_EXTENSIONS.md#channels) creates an anonymous
channel. Each movie owns its session object. Replacement closes the old
movie's launch fids.


## Start over TCP

Run the listener on the FlashVM machine. Set `HOST` to a local interface's
address and `PORT` to a decimal port. Loopback is suitable when both processes
run on the same host. A reachable interface can serve a peer on another host.

```sh
flashvm_styx_player --listen 127.0.0.1 7474 --jit --window
disvm --styx-mount-tcp 127.0.0.1 7474 --at /rpc -- --native-spawn --jit desktop-paired.dis
```

`--listen HOST PORT` accepts one connection and closes the listening socket.
Use port `0` to let the kernel choose. The first output line is
`styx listening PORT` with the actual port. `--connect HOST PORT` dials a
listener. Connect attempts share a five-second budget after name resolution.
The equivalent `--fd FD` accepts a stream supplied by a supervisor. These
choices all use the same StyxRPC session. The direct TCP carrier is plaintext
and relies on a trusted network or an independently protected stream.

See the [paired IDE guide](../../ide/DESKTOP-PAIRED.md) for the application
modules and asset layout, and the [DisVM TCP reference](../../disVM/runtime/TERMINAL-LAUNCH-CLI.md#tcp-endpoints)
for serving a remote named program or library.

## Connect two FlashVMs

Choose complementary roles so each mounted client reaches the other player's
server. The TCP listener and dialer can take either role.

```sh
flashvm_styx_player --listen 127.0.0.1 7474 --peer forward --movie view-a.swf --jit
flashvm_styx_player --connect 127.0.0.1 7474 --peer reverse --movie view-b.swf --jit
```

`forward` serves lane 0 and mounts lane 1. `reverse` serves lane 1 and mounts
lane 0. Each role serves version and attach requests while its own mount
negotiates. `--movie FILE` in peer mode loads a local startup SWF and starts
it at the first clock turn after the connection is attached. Omit `--movie`
to wait for upload through the peer connection. Each player retires its
session when the connection closes. To use an externally supplied transport,
substitute `--fd FD` for each TCP endpoint.

Each movie can [publish an object](#publishing-and-using-movie-modules) and use
[`vfs.call`](STYX_RPC_CALL.md) to invoke a published function on the other
movie. The two films own separate heaps. The session
mount in this mode contains the other FlashVM's playback and published image.
Font lookup through the Dis VFS belongs to the DisVM launch mode.

[Named channels and shared AS cells](STYX_RPC_PEER_CHANNELS.md) use the
same carrier when both FlashVMs support the service.

Set `STYXRPC_DIAGNOSTICS=1` on the `forward` player to collect named-channel
statistics. After the peer disconnects, the player writes the final queue,
transfer and lease counters to stderr. [StyxRPC diagnostics](../../lib/styxrpc/DIAGNOSTICS.md)

Enable `STYXRPC_DIAGNOSTICS=1` to time outgoing calls and
`VM_INSTRUCTION_PROFILE=1` to count executed AVM1 actions by path.
[Report reference](../../lib/styxrpc/DIAGNOSTICS.md#individual-calls)

## Unibus terminal

[Application exchange through the default vfs object](STYX_RPC_DEFAULT.md) is available to [typed Limbo clients](../../disVM/runtime/STYX-CHANNEL.md).

In a bidirectional launch, the Limbo program registers its
`chan of array of byte` with `$Unibus.attach(input, output)` and disconnects
them with `detach()`. The SWF receives `styxTerminal` with `bidir == true`.
`send(frame, Channel.NOWAIT)` queues a single counted fvd1 string and returns true
on acceptance. A false result permits a later attempt. `recv(Channel.NOWAIT)`
returns the next string or undefined. A movie can poll these methods
from `onEnterFrame`. Each direction has space for one frame. Consumption
grants credit for the next frame.

A single-frame application can define `onTerminalEvent()` on the root and
call `styxTerminal.enableNotifications()` during initialization. This hands
scheduling to the owner loop. The player calls the handler at startup, when
input or a new raster becomes available, when a terminal message or send
credit arrives, and after timer or async callback delivery. A negative
result waits for an event. Return zero when another batch is ready, or a
delay in milliseconds for scheduled work. `recv(Channel.NOWAIT)` returns
wire credit. A notified movie that enables native window input uses traced
temporary strings. The handler runs with the playback debugger active.

The [IDE terminal contract](../../ide/TERMINAL-BIDIR.md) shows how to pass
this object to the existing ActionScript adapter.

## System file handles

Movies with a mounted VFS can use the [vfs and os file methods](STYX_RPC_OS.md).

## Publishing and using movie modules

A movie can expose several typed callbacks and live Int32 properties on a
single Dis-shaped image. See [publishObject](STYX_RPC_PUBLISH_OBJECT.md).
Use [loadModule](STYX_RPC_LOAD_MODULE.md) and
[Live variable references](STYX_RPC_LIVE_VARIABLES.md) on the attached session. For a custom
UniBus exchange, use [openMessages](STYX_RPC_OPEN_MESSAGES.md).

Embedders pass `fvm_styxrpc_playback_slot(playback)` as the tree context for
`styxrpc_module_slot_tree`.

For owner and transport diagnostics, see [StyxRPC diagnostics](../../lib/styxrpc/DIAGNOSTICS.md).

## Run acceptance

Configure the SDK test build with the matching DisVM source/build and pass `-DSTYXRPC_FLASHVM_PLAYER=/path/to/flashvm_styx_player`. These tests execute the production binaries. They check clock-driven playback, pause, live VFS bindings, nested SWFs, calls to the movie’s object and retirement of old fids.

```sh
ctest --test-dir build/styxrpc -R 'styxrpc-native-player' --output-on-failure
```

Set `STYXRPC_FLASHVM_WINDOW_PLAYER` to the SDL-enabled executable. The
`styxrpc-native-window-*` tests use SDL's dummy driver and check the new
and old positions of a shape moved by a DisVM call.

The `styxrpc-native-terminal-*` tests run a `.dis` and `.swf` on the
stock pair. A key frame reaches a Limbo channel and its Unicode reply
updates the raster in the windowed run.

Run the two-player acceptance test with the project AS2 compiler, FIR and
SWL. It links the provider and caller SWFs, tests both lane assignments in
JIT and interpreter, and checks peer retirement on disconnect. `--tcp` selects
a direct TCP loopback connection. The default uses a local socket pair.

```sh
python3 ide/tests/check_flash_peers.py --tcp \
  --player build/flash/flashvm_styx_player --as2 build/as2/view/as2_viewc \
  --fir build/fir --swl build/linker/swl
```

The [AS reference check](../tests/styxrpc/peer-ref.as) binds local aliases
once, then verifies that a readiness marker becomes visible after a
[peer callback](../tests/styxrpc/peer-ref-release.as). It verifies forwarding,
value snapshots and writes through aliases after the queues close. The
[module caller](../tests/styxrpc/peer-caller.as) verifies an update through
an independently opened proxy for the peer's Int32 variable.

Add `--runtime /path/to/disvm --limbo /path/to/limbo-bootstrap` for the
mixed pair checks. The [Limbo failure driver](../../lib/styxrpc/tests/flashvm/peer_frame_failure.b)
reads the failed frame's status from `.state` and runs a replacement SWF
through `.upload` on the same connection.

See [exec](STYX_VFS_EXEC.md) for calls to executable VFS nodes.

The [paired IDE check](../../ide/DESKTOP-PAIRED.md) has the same `--tcp` switch.

[Player implementation](../src/styxrpc/player_main.c) · [DisVM mount command](https://github.com/bhgv/flashVM/blob/master/disVM/runtime/STYX-SERVING.md)
[Paired terminal input without a direct SDL route](STYX_RPC_TERMINAL_INPUT.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_playback_tick` | function | [include/flashvm/styxrpc_playback.h:49](../include/flashvm/styxrpc_playback.h#L49) |
<!-- source-links:end -->
