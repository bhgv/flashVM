# styxRpc

[Русский](../ru/styxRpc.md)

Use the service object installed for this movie’s Styx session. `styxRpc`, [vfs](vfs.md) and `os` reach the same object in the paired player.

## Result and errors

An absolute path is rooted in the session. A relative path uses the shared [working directory](styxRpc.pwd.md). The attachment supplies the actual VFS operations and remote services. Detached tasks can use the operations admitted by their worker profile.

## Availability

FlashVM extension for an attached Styx session. The canonical `styxRpc` name is available from 0.1990. Existing `styxrpc` scripts still access the same object. The stock DesktopIDE session is supplied by DisVM.

[vfs.open](vfs.open.md) · [vfs.chan](vfs.chan.md) · [vfs.status](vfs.status.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_DEFAULT.md) · [Implementation](../../../flashVM/src/styxrpc/player_services.c)
