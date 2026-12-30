# FlashVM devices in the DisVM namespace

[Русский](FLASHVM-DEVICE.ru.md) · [Tutorial](../../ide/examples/paired-terminal/UPLOAD.md) · [Command reference](STYX-FLASHVM-SERVE-FD.md)

A DisVM that receives an executable into RAM can run it on its own CPU and use
a FlashVM player exposed through a Styx mount. The sending machine, the
receiver itself or another machine can provide the player. The receiver selects
a device by its path in the namespace available to the job.

Each provider runs a DisVM gateway that attaches to one configured FlashVM
player. It publishes the interface as an ordinary VFS directory and keeps the
player session open while serving it. The receiver mounts the directory with
`--library-fd` and selects it for a named launch slot using `--flashvm`.
It can also select a device the caller has granted through `/.vfs`. At
each launch, DisVM opens `connect` in that directory and retains the acquired
device. The new job sees its interface at `/rpc` and can use the usual
`Unibus.attach` and default mixed StyxRPC exchange. The executable runs in
the receiver's private launch namespace. The player runs its SWF and handles
presentation on the machine that provides it. In the paired target, the
terminal keyboard/pointer, microphone, sound and camera are DisVM/VFS resources
with no direct guest fallback; see [I/O routing](FLASHVM-IO-MODES.md) for
implemented versus pending routes.

| File in the device | Purpose |
| --- | --- |
| `connect` | Open for reading to acquire the device. Read the ASCII line `disvm-flashvm 1` followed by a newline. Keep the fid open while using the device. |
| `.upload` | Write the SWF size as four big-endian bytes and then the SWF. The player validates and installs the completed upload. |
| `.state` | Read state and counters, or write a [playback command](../../flashVM/doc/STYX_RPC_PLAYER.md). |
| `.channels` | Open read/write for the private [named channel service](STYX-NAMED-VALUES.md) with blocking receives. |
| `ports/.channels` | Named service view for hosted Limbo jobs. The receiver mounts it at `/.channels` when available. An empty read at the beginning of a pending receive leaves the request queued, so the task can reach a migration boundary while the editor is waiting for input. |
| `ports/.unibus` | Open read/write for credited terminal messages. DisVM opens this file for `Unibus.attach`. |
| `ports/.rpc` | Open read/write for the [default mixed exchange](STYX-CHANNEL.md). |

The gateway keeps one movie session per exported device. The open `connect`
fid reserves that session for one job until its binding is released. Other jobs
can select different devices concurrently. A later acquisition reuses the
connected player and can upload its own SWF. If the selected device is missing,
busy, disconnected or has a different declaration, the receiving DisVM refuses
the launch and the caller receives the ordinary owner failure result.

The gateway and the receiver use file opens, reads, writes and clunks on the
export. The player still speaks its existing StyxRPC protocol. The device is a
DisVM native integration with Linux64 hosted launch builds. The sender needs
the [usual RAM upload and VFS launch](../examples/ram-launch/README.md).
