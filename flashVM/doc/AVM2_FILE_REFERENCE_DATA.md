# FileReference.data

[Русский](AVM2_FILE_REFERENCE_DATA.ru.md) · [Local file loading](AVM2_SWF10_FILE_LOAD.md) · [load()](AVM2_FILE_REFERENCE_LOAD.md)

`data:ByteArray` is a read-only instance property in SWF 10 or later. It returns the same managed buffer for repeated reads following successful `load()`. The buffer itself remains writable; its byte cursor is shared by all references. Position is zero at publication, length is the exact selected file size, and bytes are copied from the host, not borrowed.

Read the property in a COMPLETE handler or afterwards. Before the first successful load or during an accepted new operation it raises Error 2037. Assigning to the property raises ReferenceError 1074. An accepted browse, download or load retires the old property value; a separately held buffer survives until it becomes unreachable. `cancel()` does not resurrect an earlier value.

See the [host completion contract](FVM_AVM2_FILE_LOAD_COMPLETE.md), [implementation](../src/avm2/library_files.cpp) and [tutorial](../examples/actionscript/swf10_file_load/README.md). Check available bytes before consuming a binary field.
