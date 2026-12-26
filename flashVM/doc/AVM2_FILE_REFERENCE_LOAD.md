# FileReference.load()

[Русский](AVM2_FILE_REFERENCE_LOAD.ru.md) · [Local file loading](AVM2_SWF10_FILE_LOAD.md) · [Tutorial](../examples/actionscript/swf10_file_load/README.md)

## Syntax and purpose

```actionscript
import flash.net.FileReference;
// Instance method:
// public function load():void
```

Queue a read of the currently approved local file. No parameters or return value. The method is asynchronous: it returns after the host accepts the request, without waiting for the bytes. It is not a request for a new chooser.

## Preconditions, errors and effects

- In SWF 10 or later, use a `FileReference` following successful `browse()` selection or a file from `FileReferenceList`. An invalid or expired selection raises Error 2037.
- If that FileReference is already processing a request in the current host generation, Error 2174 is raised.
- Missing host capability, declined request or a selected size outside the ByteArray budget raises IOError 2038 (ordinary VM/host errors may also be propagated).
- Only an accepted operation clears any previous [data](AVM2_FILE_REFERENCE_DATA.md). A successful response publishes a new buffer and dispatches COMPLETE; asynchronous policy or I/O errors use the existing file host event channel.
- `cancel()` closes the serial; the host must stop or discard the read. The VM does not read the file or grant local privileges.

The caller must register listeners before initiating the request. The received buffer is available only after successful completion. See the [host setter](FVM_AVM1_SET_FILE_HOST_EX.md), [completion](FVM_AVM2_FILE_LOAD_COMPLETE.md), [implementation](../src/avm2/library_files.cpp) and [runnable example](../examples/actionscript/swf10_file_load/FileReferenceLoadTutorial.as).
