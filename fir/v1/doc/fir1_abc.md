# fir1 abc

[Русский](fir1_abc.ru.md) · [FIR API](fir_abc.md)

`fir1 abc INPUT OUTPUT` reads a text FIR file and writes binary ABC 46.16.
The paths must differ. The command verifies INPUT and stages the complete
ABC before opening OUTPUT. Exit status 0 means success, 1 means a
compilation or write error, and 2 means invalid arguments or failure to
open the input or staging stream. Diagnostics go to stderr.

Run this example from the repository root with FIR 0.74 and SWL 0.3.20
on PATH. The first command checks and compiles the scalar sample. The
second wraps it as compressed SWF 9. The source and expected output are
available in the repository. Opening the movie prints 36 and 42.

```sh
fir1 abc fir/v1/examples/as3/variables.fir sample.abc
swl abc sample.swf sample.abc
```

The files are build products and can be removed after the run. The same
backend is available from the host driver via `--swf9` and from DisVM via
the native compiler service. [Sample and trace](../examples/as3/README.md) · [Packager](../../../linker/swl_abc.md) · [DisVM compiler](../../../ide/COMPILER-SERVICE.md)

The FIR 0.80 scalar AS3 source profile supports brace-delimited `if`,
`else`, `while`, `for`, `break` and `continue`. Declare `Number` bindings
at script level. A `for` header can assign to an existing binding and
update it with postfix `++` or `--`. At script level the initializer can
declare one or more initialized Number variables with `var`. Those variables
remain in scope after the loop. The initializer assignments and step can
each contain comma-separated updates. `continue` executes every step in
order before testing the condition again. Each clause is optional.
A braced `do { body } while (condition);` runs the body before the first
test. `continue` jumps to the test and `break` jumps to the exit. A debugger
breakpoint on the final `while` line stops at each reached condition.
`condition ? first : second` produces the value of the selected branch.
Zero and NaN select the second branch. A chain of
conditional expressions groups from the right.
The [debug compiler entry](../include/fir_abc.h) lowers file and line marks
to ABC `debugfile` and `debugline` for Dis IDE Debug.
[Control flow fixture](../../../flashVM/tests/fixtures/avm2/scalar/control.as)

Prefix and postfix `++` and `--` on a Number local also work inside
scalar expressions. Prefix yields the new value and postfix yields the old
one. Operands evaluate left to right, and compound assignment reads the
target before evaluating its right side. Conditional expressions and
short-circuit operators skip the unused branch or right operand.

Scalar AS3 accepts `true`, `false` and script-level Boolean locals. A
Boolean annotation or assignment converts a Number using AS3 truthiness.
An unannotated local initialized with a Boolean also uses a Boolean slot.
Conditions and `!` accept either scalar type. Both arms of a conditional
expression can be Number or both can be Boolean. `&&` and `||` accept pairs
of either type and return the selected operand using AS3 truthiness.

The FIR 0.81 project source profile accepts an entry script and imported
public package functions. A library takes Number parameters and returns a
Number. The Dis compiler checks each import and call, emits separate ABC
blocks and links the used sources into SWF 9.
[Project build](../../../ide/COMPILER-SERVICE.md#as3-projects) ·
[Source API](fir_source_abc_module.md) · [Link checks](fir_abc_check_links.md) · [Emitter](fir_abc_module.md)

Native projects accept one-argument calls to `int`, `uint`, `Number`,
`Boolean` and `String` in expressions and as statements. Integer conversions
keep ActionScript's signed or unsigned 32-bit result. The public `String`
call converts null to the string `"null"`. A local callable with the same
name takes precedence, and a discarded value still evaluates its operand.
[Native project test](../../../flashVM/tests/fixtures/avm2/project/asinc/DefaultsDocument.as3)

Native class methods can create synchronous function expressions with typed
parameters and results. Nested and sibling closures share mutable captures
after their defining method returns. A named function expression binds its
recursive name inside its own body. The project fixture checks these cases
and a typed closure with a missing return path.
[Closure lowering](../compiler/source_tasks.inc) · [Project playback](../../../disVM/runtime/test_as3_project_playback.py)

Native projects retain literal annotations on class, interface, member and
package function traits. A named argument keeps its key and a positional
argument uses the empty key. A declaration with several fields attaches the
same annotations to each field. Trait references list the annotation closest
to the declaration first, as Flex does. Constructor annotations are accepted
with the initializer syntax. [Metadata encoder](../compiler/abc_metadata.inc) ·
[Project check](../../../disVM/runtime/test_as3_metadata.py)

Text FIR can look up a public global, construct an object and pass a computed
key to `getproperty` or `setproperty` through ABC `MultinameL`. In the
[example](../examples/as3/computed-members.fir), these operations store `42`
on an Object and read it back for `trace`. Build it from the repository root
with the same FIR and SWL commands.

```sh
fir1 abc fir/v1/examples/as3/computed-members.fir computed.abc
swl abc computed.swf computed.abc
```

In a native project, Coco/R parses `new XML`, `XMLList`, `Namespace` and
`QName`, public selectors and method calls. An inferred managed `const`
retains the constructed value. A computed key can update an attribute on
that XML object. The `Main.as3` example uses normal Build and Debug and
checks its trace in FlashVM.
[Project fixture](../../../flashVM/tests/fixtures/avm2/project/Main.as3)

The shared Coco/R lexical goal recognizes XML and XMLList literals. Content
and attribute substitutions use the corresponding ABC escapes. An entry
script can declare `namespace` with a string URI and open it with `use
namespace`. Computed names use the set of open namespaces. The `ns::name`
qualifier selects a specific namespace. `default xml namespace` sets the XML
default for the active method.
[Native AS3 example](../../../flashVM/tests/fixtures/avm2/project/Main.as3)
