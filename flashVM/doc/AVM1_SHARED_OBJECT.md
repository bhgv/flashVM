# Save local data with SharedObject

[Русский](AVM1_SHARED_OBJECT.ru.md) · [Host storage](FVM_AVM1_SET_SHARED_OBJECT_STORAGE.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

Use `SharedObject.getLocal()` to keep data between runs of a SWF. The same
name and scope return the same live object within a context. The `data`
property contains the record. Update its fields and call `flush()` when the
change needs to be saved immediately.

## Count movie launches

Put this script on a one-frame SWF 8 timeline.

```actionscript
var settings = SharedObject.getLocal("launches");
this.createTextField("message", 1, 8, 8, 220, 24);
if (settings == null) {
    message.text = "Storage unavailable";
} else {
    if (settings.data.count == undefined) {
        settings.data.count = 0;
    }
    settings.data.count += 1;
    message.text = "Launch " + settings.data.count;
    if (settings.flush() == false) {
        message.text += " (save failed)";
    }
}
```

Run the same SWF twice in the desktop player. The first run displays
`Launch 1` on a fresh profile and the next displays `Launch 2`. Closing the
player saves changed records that have a working host store. The desktop
uses the platform's per-user FlashVM data directory. An existing directory
specified by `FLASHVM_SHARED_OBJECTS_DIR` selects a different profile.

`getLocal(name)` scopes the object to the calling movie's source path.
`getLocal(name, localPath)` accepts the movie path or an ancestor path.
For example, `"/"` shares a record within the source origin. HTTP origins
and local files use independent namespaces. A secure Boolean true requires
an HTTPS source and uses the secure namespace. An invalid scope or a storage
read failure returns null. A missing file starts with empty data.

`getSize()` measures the current encoded record in bytes. `clear()` removes
the saved record and creates an empty data object. `flush(minDiskSpace)`
requests a minimum amount of available space in bytes. The desktop returns
a Boolean result. The quota dialog remains open.

SOL support covers AMF0 scalars, anonymous objects, sparse arrays, dense
array input, dates, XML documents and complex-object references. The writer
uses ECMA Array records and skips functions and native handles. Local SOL
files are limited to 1 MiB. An embedder without a storage callback keeps
local objects for the lifetime of the context.

## Use the local record from AS3

`flash.net.SharedObject.getLocal()` uses the same host store. AS3 reads
AMF0 and AMF3 SOL files. Set `SharedObject.defaultObjectEncoding` to
`ObjectEncoding.AMF0` or `ObjectEncoding.AMF3` before opening a record.
The initial default is AMF3. Each open instance has its own writable
`objectEncoding` for subsequent saves. An invalid encoding raises
`ArgumentError #2008`. Use AMF0 for records shared with AVM1. AMF3
preserves ordinary objects, arrays, dates, ByteArray and shared references.
Save a record containing a legacy XMLDocument with AMF0. Support for AMF3
class aliases, XML values and serialization hooks in SOL files remains open.

`setProperty(name, value)` updates the live `data` object.
`setProperty(name)` and `setProperty(name, null)` remove the field.
`flush(minDiskSpace)` returns `SharedObjectFlushStatus.FLUSHED` after
the host commits the record. A failed write reports error 2130 in AS3
and a later flush can retry the same data. The owner saves changed graphs
when the context closes. The AS3 test opens an AMF0 record under the AMF3
default and checks the restored field values, XMLDocument and shared references.
[AMF0 fixture](../tests/fixtures/avm2/demo/Player9SharedObjectMovie.as) ·
[AMF3 fixture](../tests/fixtures/avm2/demo/Player9SharedObjectEncodingMovie.as) ·
[Hosted round trip](../tests/reference/avm2_shared_object.cpp)


## Synchronize an AS3 object over RTMP

Create a remote object within an admitted application and attach it to the
same NetConnection used for calls and streams. A Boolean persistence argument
of `true` requests server-side storage. A matching explicit application URL
or a null URL selects the connection's application. With the secure argument
set, the application must use RTMPS.

Listen for `SyncEvent.SYNC` to observe the initial data and subsequent changes.
Change entries carry a code such as `change`, `delete`, `success` or `clear`.
The corresponding data changes are visible when the event runs.
`setProperty()` schedules a change. After assigning directly to a field of
`data`, use `setDirty(name)` to schedule its value. The default automatic
rate is ten updates per second. Set `fps = 0` and call `flush()` for manual
delivery. A flush queues one bounded message. `pending` means some changes
still need another flush or the initial subscription confirmation. The
session may remain open after `SharedObject.close()` releases the object.

Set `client` to the object containing the methods a server can call and use
`send(method, ...args)` for a message back to the server. AMF0 values share a
reference table within each argument list. AMF3 uses an AVMPlus wrapper for
each value, with references scoped to that value. FlashVM queues RTMP type
19 and accepts types 19 and 16. The owner processes the complete message
before delivering any changes. The current transport accepts up to 32 KiB
per message and 32 subscriptions per application session.

Pass `--rtmp-sessions --rtmp-endpoint rtmp://127.0.0.1:19350/live` for a disk SWF
using native desktop RTMP with a local application on that port. The movie
must allow network use. The [fixture](../tests/fixtures/avm2/demo/Player9RemoteSharedMovie.as)
shows the connection, synchronization, explicit flush and client callback.
The [loopback test](../frontend/tests/rtmp_remote_shared.py) supplies an independent
application peer and verifies the bytes sent by the player. Local offline
persistence for remote objects, additional connect parameters remain open.
[Host transport](FVM_AVM1_SET_RTMP_TRANSPORT.md) ·
[Owner event delivery](FVM_AVM1_RTMP_UPDATE.md)


## Profile-wide storage calls

`SharedObject.getDiskUsage(url)` and `SharedObject.deleteAll(url)` coerce their
required argument to String. With null they raise `TypeError #2007`. With
a string they raise `Error #2014`, as observed in Adobe Projector using SWF 9.
These calls leave open objects and stored records intact. Use `size` to
measure an open object and `clear()` to clear that record.
[Runtime](../src/avm2/library_shared_object.cpp) ·
[Hosted regression](../tests/reference/avm2_shared_object.cpp)


## Open records saved by Flash Player

Set `FLASHVM_SHARED_OBJECTS_FORMAT=adobe` before launching the desktop player
to select the Adobe AMF0 SOL format. The player reads and writes its encoded
keys with a `shared-adobe-` filename prefix under the configured profile.
The default `flashvm` format continues to use `shared-`. The app uses its
own movie scope and filename rules in both formats.

Flash Player 7 and 8 reserve index zero for the top-level `data` object and
assign references to XML documents. Fields pointing to `data` restore as undefined. The historical FlashVM format starts its table
at the first nested object or array. Both use the same TCSO file signature.
Choose the format from the record's origin before opening it.
[Host format selection](FVM_AVM1_SET_SHARED_OBJECT_STORAGE_EX.md)


## Restore a registered class

Register the same class name before opening its record on every run. AMF0
stores the alias and the object's enumerable data. On reload, the receiving
movie supplies its own prototype and constructor. Give the constructor
defaults that preserve the stored values.

```actionscript
function Preferences() {
    if (this.volume == undefined) {
        this.volume = 70;
    }
}
Object.registerClass("demo.Preferences", Preferences);
var settings = SharedObject.getLocal("preferences");
if (settings != null && settings.data.audio == undefined) {
    settings.data.audio = new Preferences();
    settings.flush();
}
```

The constructor sees the decoded object and can obtain the same fully loaded
record through `getLocal()`. An unknown alias restores as an ordinary Object.
Reading a malformed record finishes before any user constructor runs. Typed
arguments read from LocalConnection remain ordinary data objects.
[Alias resolution](../src/standard/shared/sol_class.cpp) ·
[Typed round trip](../tests/avm1_typed_shared_object.cpp)

[Runtime](../src/standard/shared/shared_object.cpp) · [Player regression](../frontend/tests/shared_object_storage.py)
