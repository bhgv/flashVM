# fir_abc_class_dispose

[Русский](fir_abc_class_dispose.ru.md) · [Declaration](../include/fir_abc_class.h) · [Implementation](../compiler/source_class.c)

`fir_abc_class_dispose(source)` in `fir1_source_api` closes the explicit
constructor and method streams owned by `source` and frees its member
table. Pass an initialized result of [fir_source_abc_class](fir_source_abc_class.md),
a zero-initialized table, or NULL. The function clears the complete supplied
structure and returns no value. Call it after the final use of borrowed
members and streams. The caller closes its own input and entry streams.
