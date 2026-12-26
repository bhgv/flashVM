# flash.net.FileReference.load

[Русский](../ru/flash.net.FileReference.load.md) · [API](../../../../flashVM/doc/AVM2_FILE_REFERENCE_LOAD.md)

`load():void` queues local reading after an approved selection. No path is passed by ActionScript. Register SELECT and COMPLETE before browsing; data is available only after successful completion. Missing selection, busy service and missing host opt-in raise errors 2037, 2174 and 2038 respectively. Available beginning with SWF 10.

[Tutorial](../../../../flashVM/examples/actionscript/swf10_file_load/README.md)
