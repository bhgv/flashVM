# Channel.SRECORD_DATA

[Русский](../ru/Channel.SRECORD_DATA.md)

Select the payload view of a serialized record on a compatible channel.

## Syntax

```actionscript
Channel.SRECORD_DATA:Number = 8
```

## Result and errors

A compatible receive returns `SRecordData`. Its bytes omit the record envelope. On a named channel a dense Array of integers `0..255` sends an opaque byte payload. [SRECORD](Channel.SRECORD.md) selects the complete record and cannot be combined with this flag.

## Availability

FlashVM extension for AS1/AS2 with an attached Styx session. The paired DesktopIDE uses DisVM for its session.

## Example

With a receiver waiting on `/records`, send a body containing two bytes. A receive in the same view can inspect those payload bytes.

```actionscript
var port = vfs.chan("/records");
port.send([0, 255], Channel.SRECORD_DATA);
port.delete();
```

[Channel.SRECORD](Channel.SRECORD.md) · [vfs.chan](vfs.chan.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_NAMED_SEND.md) · [Implementation](../../../flashVM/src/capi/channel_options.h)
