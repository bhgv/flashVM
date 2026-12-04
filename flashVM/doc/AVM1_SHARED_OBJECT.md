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
a Boolean result. The quota dialog and remote SharedObject APIs remain open.

SOL support covers AMF0 scalars, anonymous objects, sparse arrays, dense
array input, dates, XML documents and complex-object references. The writer
uses ECMA Array records and skips functions and native handles. Typed classes
and AMF3 remain open. The maximum file size is 1 MiB. An embedder without
a storage callback keeps local objects for the lifetime of the context.

[Runtime](../src/standard/shared/shared_object.cpp) · [Player regression](../frontend/tests/shared_object_storage.py)
