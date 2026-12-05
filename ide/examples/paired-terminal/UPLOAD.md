# Run the uploaded terminal on a selected FlashVM device

[Русский](UPLOAD.ru.md) · [Device overview](../../../disVM/runtime/FLASHVM-DEVICE.md) · [Command reference](../../../disVM/runtime/STYX-FLASHVM-SERVE-FD.md)

## Try it on one machine

Build the [paired terminal bytecode](README.md#build). Use an SDK-enabled
`disvm`, the native Limbo compiler and `flashvm_styx_player` with SDL2. The
launcher needs Python 3 and uses separate processes, working directories and
connected TCP streams on loopback. `SDL_VIDEODRIVER=dummy` runs the example
without an attached display.

```sh
SDL_VIDEODRIVER=dummy python3 launch-upload.py /path/to/disvm \
  /path/to/flashvm_styx_player /path/to/limbo-native \
  --directory /output/terminal --screen peer --capture peer.ppm
```

Choose `--screen sender` for the uploader's player, `--screen receiver` for the
receiver's player, or `--screen peer` for a third provider. Add `--jit` to use
JIT in DisVM and FlashVM. The default uses the interpreters. `--window` shows
the selected player's window when an SDL video display is available.

The launcher starts three players. The local and independent exports are
mounted at `/screens/receiver` and `/screens/peer`. In the `sender` case,
the uploader mounts its export at `/offered-screen` and binds it to its
`/.vfs`, which is available to the job through the launch session. The launcher
uploads `terminal.dis` once as `job.dis`. [`uploaded-caller.b`](uploaded-caller.b)
first checks that the
receiver refuses a launch with a missing device. It then uses
`Vfsnative.run("/peer/programs/job.dis")` twice and checks the reported exit
status. In each job, [`terminal.b`](terminal.b) uploads the SWF to `/rpc/.upload`,
attaches ordinary input and output channels, and writes `start` to `/rpc/.state`.
It checks the two Unicode replies from [`terminal.as`](terminal.as).

The launcher checks the final frame on the selected player and verifies that
the other players remained idle. Successful output begins with `PASS` and
names the selected role. `--capture` saves the checked PPM. The launcher
reaps the child processes and the temporary working directories after the run.

## Connect separate hosts

On the player host, start `flashvm_styx_player --fd PLAYER_END --window` or
use a running FlashVM daemon. With a connected export descriptor `3` and the
gateway's end of the player stream on `4`, run the export below. The operator
provides the connected streams.

```sh
disvm --styx-flashvm-serve-fd 3 --player-fd 4
```

On the receiving host, put `terminal.swf` in the working directory. Descriptor
`3` is the receiving end of the uploader's launch connection. Descriptor `4`
is the receiving end of the player's export connection. `owner.dis` is the
receiver's default launch image, independent of the reserved `job.dis` slot.

```sh
disvm --styx-serve-fd 3 --persistent \
  --receive-as job.dis --flashvm /screens/lab \
  --library-fd 4 --library-at /screens/lab \
  -- --native-spawn owner.dis
```

On the uploader, pass `--upload terminal.dis job.dis` to the [normal mounted
launch command](../../../disVM/examples/ram-launch/README.md). Invoke
`Vfsnative.run("/peer/programs/job.dis")` in Limbo or run the mounted image
from an Inferno shell. Select a different device for another slot by giving
its VFS path to `--flashvm`. Close the upload session when finished to release
its RAM files and the receiver's mounts.
