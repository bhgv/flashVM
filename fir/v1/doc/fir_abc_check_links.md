# fir_abc_check_links

[Русский](fir_abc_check_links.ru.md) · [Declaration](../include/fir_abc_project.h) · [Emitter](fir_abc_module.md)

`fir_abc_check_links(module, unit, providers, count, diagnostic, error, capacity)`
takes a verified FIR module and the copied metadata of its AS3 source.
`providers` is a borrowed array of `count` source units with distinct
exported names. The project build supplies it after resolving duplicate
definitions in the dependency set. External ABC providers may specify trailing
`optional_parameters` and `variadic` on [FirAbcSourceUnit](../include/fir_abc_project.h).
The call checks explicit imports and the arity of each Number call.
Frame scripts call package functions with zero arguments. The player supplies
the native `Sprite` and `MovieClip` bases.

The function returns 1 for a match. On failure it returns zero and fills
the required `diagnostic` and optional `error` buffer of `capacity` bytes.
Import failures carry a UTF-8 byte range. Call signature failures carry
the line of the enclosing statement. The checker retains no inputs and
opens no streams. Link the emitted blocks with [SWL](../../../linker/swl_link_abc_movie.md).
