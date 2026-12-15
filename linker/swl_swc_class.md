# swl_swc_class

[Русский](swl_swc_class.ru.md) · [Declaration](include/swl_swc.h) · [Implementation](src/swc_abc.c)

Include `swl_swc.h` and link `swl_core` with `fvm_zlib`.
`swl_swc_class(library, definition, output, visitor, user)` reads
class metadata from a Player 9 SWC without loading its ABC into a VM.
Available in SWL 0.3.31. SWL 0.3.32 includes the protected namespace and
its instance traits.

| Argument | Meaning |
| --- | --- |
| `library` | Borrowed result of [swl_read_swc](swl_read_swc.md). |
| `definition` | Borrowed public class definition from the same library. |
| `output` | Required writable `SwlSwcClass`. Receives the superclass name, constructor arity, default count, rest flag, class flags and up to `SWL_SWC_INTERFACE_LIMIT` direct interface names. The borrowed `protected_uri` has `protected_size` bytes and is null when the instance declares no protected namespace. |
| `visitor`, `user` | Optional synchronous callback and its caller state. It receives supported public instance traits, traits in the class's declared protected namespace and methods and accessors in its interface namespace. Protected traits use the local name and set `protected_member`. Interface signatures use the local name. Return zero to abort. |

Returns 1 on success. A zero result leaves `output` untouched. Invalid
metadata, a missing class, an unsupported reported signature, allocation failure
and a rejected callback can return zero. The callback can receive a prefix
of the traits before a later error. Callback arguments and the formal-type array
live through the call. Counted QName bytes remain borrowed from the library
until [swl_dispose_swc](swl_dispose_swc.md). A null local name in a type marks
the ABC wildcard. Public QNames and fixed names with a singleton public
package set can represent types. Rebuild consumers of `SwlSwcClass` and
`SwlSwcMember` for the expanded structures in SWL 0.3.32.

This scan reports signatures and constructor arity. It neither evaluates
default values nor verifies method instructions. It runs in memory and lends
immutable input views, so independent caller outputs can be used concurrently.
The [source compiler](../disVM/compiler/abc_binary.c) uses these signatures
for superclass and interface checks. See the [inheritance fixture](../ide/dis/examples/as3-inheritance/README.md).
