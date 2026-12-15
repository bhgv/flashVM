# swl_swc_class

[Русский](swl_swc_class.ru.md) · [Declaration](include/swl_swc.h) · [Implementation](src/swc_abc.c)

Include `swl_swc.h` and link `swl_core` with `fvm_zlib`.
`swl_swc_class(library, definition, output, visitor, user)` reads
class metadata from a Player 9 SWC without loading its ABC into a VM.
Available in SWL 0.3.30.

| Argument | Meaning |
| --- | --- |
| `library` | Borrowed result of [swl_read_swc](swl_read_swc.md). |
| `definition` | Borrowed public class definition from the same library. |
| `output` | Required writable `SwlSwcClass`. Receives the superclass QName, constructor arity, default count, rest flag and class flags. |
| `visitor`, `user` | Optional synchronous callback and its caller state. The callback receives a public instance slot, constant, method, getter or setter. Return zero to abort. |

Returns 1 on success. A zero result leaves `output` untouched. Invalid
metadata, a missing class, an unsupported public signature, allocation failure
and a rejected callback can return zero. The callback can receive a prefix
of the traits before a later error. Callback arguments and the formal-type array
live through the call. Counted QName bytes remain borrowed from the library
until [swl_dispose_swc](swl_dispose_swc.md). A null local name in a type marks
the ABC wildcard. Ordinary types use public QNames.

This scan reports signatures and constructor arity. It neither evaluates
default values nor verifies method instructions. It runs in memory and lends
immutable input views, so independent caller outputs can be used concurrently.
The [source compiler](../disVM/compiler/abc_binary.c) uses these signatures
for superclass checks. See the [inheritance fixture](../ide/dis/examples/as3-inheritance/README.md).
