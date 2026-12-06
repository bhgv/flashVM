# vfs

[Русский](../ru/vfs.md)

Use the paired FlashVM movie’s attached Styx session. The session has one working directory and provides ordinary file operations plus admitted RPC and messaging services.

## Result and errors

Use [open](vfs.open.md) for a file with a retained fid and byte position. Use [read](vfs.read.md) or [write](vfs.write.md) for a single transfer at an explicit byte offset. [Chan](vfs.chan.md) opens a named participant. [Status](vfs.status.md) describes the attachment or an open launch ticket.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

[styxRpc](styxRpc.md) · [fs](fs.md) · [vfs.attr](vfs.attr.md) · [vfs.exec](vfs.exec.md) · [vfs.opendir](vfs.opendir.md) · [vfs.mkdir](vfs.mkdir.md) · [vfs.rm](vfs.rm.md) · [styxRpc.cd](styxRpc.cd.md) · [styxRpc.pwd](styxRpc.pwd.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_DEFAULT.md) · [Implementation](../../../flashVM/src/styxrpc/player_services.c)
