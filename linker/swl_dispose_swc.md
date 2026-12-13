# swl_dispose_swc

[Русский](swl_dispose_swc.ru.md) · [Declaration](include/swl_swc.h) · [Implementation](src/swc.c)

`swl_dispose_swc(library)` takes a non-null writable
[SwlSwc](include/swl_swc.h) initialized by [swl_read_swc](swl_read_swc.md)
or already empty. It releases the owned movie, block array and definitions,
then zeroes the object. Borrowed block and name pointers expire at that
call. The function returns no value and performs no I/O. Call it when
consumers of the library views have finished.
