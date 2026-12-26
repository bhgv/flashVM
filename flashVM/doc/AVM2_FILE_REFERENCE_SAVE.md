# FileReference.save()

[Русский](AVM2_FILE_REFERENCE_SAVE.ru.md) · [Host C API](FVM_AVM2_FILE_SAVE_VIEW.md) · [Tutorial](../examples/actionscript/swf10_file_save/README.md)

## Syntax

```actionscript
import flash.net.FileReference;
// public function save(data:*, defaultFileName:String = null):void
```

Starting with SWF 10, queue the saving of a snapshot to a destination approved by the host. This method does not choose a filesystem path or wait for actual output.

| Parameter | Meaning |
|---|---|
| data | String (UTF-8 without byte-order mark, including embedded NUL), ByteArray (all visible bytes, independent of position and endian), or XML (markup serialized using the VM XML formatter). Other values are rejected. |
| defaultFileName | Optional display basename, not a path. Null or empty means unspecified. The chooser may replace it. |

No return value. The host must explicitly support SAVE, receive the snapshot, resolve the destination according to its own host contract. The standalone Linux adapter does not require a gesture or source authorization.

## Errors, events, and ownership

- An outstanding operation on the same FileReference raises Error 2174.
- Unsupported data types or invalid names, including path separators, colon or control bytes, raise ArgumentError 2004.
- Missing or declining SAVE host raises IOError 2038. Ordinary native allocation/work-limit errors can also propagate. The snapshot is bounded by the ByteArray memory limit.
- On acceptance, previous loaded data is cleared. The source ByteArray and cursor are not modified; later edits cannot change the accepted snapshot.
- The owner host delivers SELECT (with destination basename and exact byte count), OPEN, optional PROGRESS, then COMPLETE. Local failures or consent denial use the existing I/O/security event channel. Cancel fences the serial; stale updates cannot emit events.
- This method can be called from application code, including an ordinary user command. No built-in filesystem access is granted. The legacy setter and SWF9 profile do not expose this service.

See the [shared lifecycle](../src/standard/file_reference_state.cpp), [native method](../src/avm2/library_files.cpp), [event handling](../src/standard/file_reference.cpp) and [host contract](FVM_AVM2_FILE_SAVE_VIEW.md). Linux supports the [default SWF chooser or explicit GTK adapter](LINUX_FILE_REFERENCE_SAVE.md). Historical Adobe Player errors, exact gesture constraints and other platform adapters still require separate acceptance.
