# fir_abc_document

[Русский](fir_abc_document.ru.md) · [Declaration](../include/fir_abc_class.h) · [Implementation](../compiler/abc_program.c)

`fir_abc_document(output, entry, unit, declarations, providers, count,
optimize, source, diagnostic, error, capacity)` in `fir1_ir` assembles an
ABC 46.16 document. Give it the parsed constructor FIR in `entry`, the
`unit` and `declarations` from [the source compiler](fir_source_abc_class.md),
and `count` distinct package `providers`. The method parser reuses the
caller-owned `entry` workspace during emission.

For an authored superclass, resolve the chain and provide the effective player
base in `unit.base` before emission. Set each class's borrowed `parent`
and keep its source metadata alive. Emit ancestors as separate lazy blocks.
Inheritance retains public Number fields, public methods and lexical private names.
The method and constructor signatures encode trailing Number defaults.
A base constructor call may omit these arguments. Method parameters marked
in `wildcard_parameters` use the ABC wildcard type. Override and interface
checks compare those positions as part of the signature.
[Project caller](../../../disVM/compiler/abc_sources.c)

For `FIR_ABC_INTERFACE`, provide the declared abstract signatures in
`declarations`. The output contains method traits without bodies and uses the
interface namespace expected by typed calls. Getters and setters use their own
trait kinds and resolve independently. For classes, `unit.interfaces`
contains the resolved direct interface references. The project caller checks
the interface graph and inherited public method signatures before emission.

`optimize` selects verified optimization with 1 or unoptimized lowering
with 0. `source` sets the `debugfile` value for each body. NULL omits debug
positions. The required `diagnostic` receives source errors and the optional
`error` buffer accepts `capacity` bytes. The function returns 1 after writing
the complete block. A compiler rejection preserves `output`. A failure of
the caller's stream can leave a prefix. Caller-owned streams and declarations
are borrowed throughout. Serialize calls with the generated FIR parser.

Bind the document QName when linking the block into
[a movie](../../../linker/swl_link_abc_movie.md) or
[an authored timeline](../../../linker/swl_link_abc_scene.md).
[Emit a source span](fir_abc_document_span.md)
