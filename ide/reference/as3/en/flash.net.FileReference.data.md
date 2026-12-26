# flash.net.FileReference.data

[Русский](../ru/flash.net.FileReference.data.md) · [API](../../../../flashVM/doc/AVM2_FILE_REFERENCE_DATA.md)

`data:ByteArray` is a read-only property containing the managed buffer after a successful local load, beginning with SWF 10. The buffer may be changed or retained independently. At completion its position is zero; before load, while a new accepted operation is pending, or after cancellation, reading absent data raises 2037.

[Tutorial](../../../../flashVM/examples/actionscript/swf10_file_load/README.md)
