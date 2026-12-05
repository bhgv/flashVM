# disvm --styx-flashvm-serve-fd

[Русский](STYX-FLASHVM-SERVE-FD.ru.md) · [Device files](FLASHVM-DEVICE.md) · [Example](../../ide/examples/paired-terminal/UPLOAD.md)

Export one FlashVM player as a directory on an already connected Styx stream.
Use the Linux64 `disvm` from the SDK-enabled native build and a
[`flashvm_styx_player`](../../flashVM/doc/STYX_RPC_PLAYER.md).

```sh
disvm --styx-flashvm-serve-fd EXPORT_FD \
  (--player-fd PLAYER_FD | --player-unix SOCKET) [--assets ABSOLUTE_PACKAGE]
```

| Argument | Meaning |
| --- | --- |
| `EXPORT_FD` | Connected stream descriptor ≥ 3. The receiving DisVM uses the other end with `--library-fd`. The export speaks ordinary Styx on this stream. |
| `--player-fd PLAYER_FD` | Connect the gateway's Styx session on the delegated stream descriptor ≥ 3. Pass the player's other end to `flashvm_styx_player --fd`. The export and player streams must be distinct. |
| `--player-unix SOCKET` | Connect to a running player's local daemon socket by absolute filesystem path. The daemon must be ready to accept the session. |
| `--assets ABSOLUTE_PACKAGE` | Optional read-only directory or supported archive for access from the player on the reverse lane. Put directories such as `fonts` at its root. The default reverse lane has no package. |

Run the export while its device is needed. It keeps the player session and
waits for the export stream to close. The export accepts one delegated
connection. It closes the gateway's file and player handles at exit. An
existing player daemon keeps its own process lifetime. The command exits `0`
after serving the export, `1` when it cannot initialize the package or player
session, and `2` for invalid syntax or unusable stream descriptors.

On the receiving DisVM, select an absolute device directory for a named slot
of a `--styx-serve-fd --persistent` listener. Put `--flashvm` immediately after
`--receive-as NAME.dis` or `--execute-as NAME.dis IMAGE.dis`. The whole job
gets `/rpc` and `/.channels` bound to the selected device and its named channel
service, along with the associated Unibus binding.
Omitting the flag uses the ordinary job configuration. The optional listener
`--assets ABSOLUTE_PACKAGE` before the named slots mounts the receiver's
read-only application assets at `/ide-assets` and selects its module import
directory. This permits an uploaded application to load a matching installed
bundle on the receiver.

```sh
disvm --styx-serve-fd 3 --persistent \
  --receive-as job.dis --flashvm /screens/lab \
  --library-fd 4 --library-at /screens/lab \
  -- --native-spawn owner.dis
```

The [tutorial](../../ide/examples/paired-terminal/UPLOAD.md) supplies the
connections, binaries and launch caller used by this setup. See also the
[DisVM terminal launch command reference](TERMINAL-LAUNCH-CLI.md).
