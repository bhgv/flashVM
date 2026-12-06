# styxRpc.pwd

[Русский](../ru/styxRpc.pwd.md)

Read the absolute working directory of the active Styx session. A new movie starts at the attachment root.

## Syntax

```actionscript
styxRpc.pwd():String
```

## Contract

Takes no arguments. Returns a string snapshot without wire I/O. It survives later [directory changes](styxRpc.cd.md). The current movie and detached tasks can have separate session paths.

## Availability

FlashVM extension · canonical name from 0.1990 · attached Styx session

## Example

```actionscript
trace(styxRpc.pwd());
```

[Provider guide](../../../flashVM/doc/STYX_VFS_PWD.md)
