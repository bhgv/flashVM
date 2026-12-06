# channel.SRECORD

[Русский](../ru/channel.SRECORD.md)

Select the complete serialized record on a channel that exposes an S-record view.

## Syntax

```actionscript
channel.SRECORD:Number = 4
```

## Result and errors

A compatible receive returns an `SRecord`. Its bytes include the record envelope. For a named port, send an existing record object or a dense byte Array holding one valid encoded record. Wire validation still applies. [SRECORD_DATA](channel.SRECORD_DATA.md) selects the body and cannot be combined with this flag.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

With a compatible record sent to `/records`, inspect the length of its complete serialization.

```actionscript
var port = vfs.chan("/records");
var record = port.recv(channel.SRECORD);
trace(record.bytes().length);
port.delete();
```

[channel.SRECORD_DATA](channel.SRECORD_DATA.md) · [vfs.chan](vfs.chan.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_CHAN_RECV.md) · [Implementation](../../../flashVM/src/capi/channel_options.h)
