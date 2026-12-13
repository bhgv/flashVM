# fir_abc_module

[Русский](fir_abc_module.ru.md) · [Declaration](../include/fir_abc_project.h) · [Link checks](fir_abc_check_links.md)

`fir_abc_module(output, module, unit, source, error, capacity)` uses the
`fir1_ir` backend to write one ABC 46.16 block into the caller's `output`
stream. `module` is borrowed FIR. `unit` supplies the package function
name and Number formal count, the name and native base of a
document class, or the entry script. Pass NULL
to emit an ordinary scalar script. `source` optionally supplies the
debugfile spelling. Pass NULL to omit debug locations. `error` and
`capacity` identify an optional message buffer.

The function returns 1 after successful emission. Verification or
lowering failure preserves the output. An I/O error can leave a prefix.
The caller closes the stream and can combine blocks with
[SWL](../../../linker/swl_link_abc_movie.md). For a document class, use its
exported QName as `document_class` when linking the SWF.
