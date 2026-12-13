# fir_abc_check_class_links

[Русский](fir_abc_check_class_links.ru.md) · [Declaration](../include/fir_abc_class.h) · [Implementation](../compiler/abc_bind.c)

`fir_abc_check_class_links(module, unit, declarations, providers, count,
diagnostic, error, capacity)` in `fir1_ir` borrows the verified `module`,
its `unit` metadata, the document `declarations`, and `count` distinct
package providers. The checker resolves imports, slots, method arity, and
Number result use. Bound frame callbacks require a method without parameters.

Returns 1 if the references match. A rejection returns 0 and writes into
the required `diagnostic` and optional `error` buffer of `capacity` bytes.
Bad imports carry their token range. Bad calls and member references carry
their statement line. The function retains no inputs and uses no streams.
[Document emitter](fir_abc_document.md)
