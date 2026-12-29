# SWF 9 compatibility matrix

[Русский](SWF9_MATRIX.ru.md) · [Completion plan](SWF9_COMPLETION.md)

The matrix connects the SWF reader, the AVM2 wire instructions, the
Player 9 API catalogue and the FlashVM extensions to executable checks.
The links in each row identify its source of truth. A corpus case
establishes the behavior it exercises. Build options and cases still to
verify appear alongside that evidence.

## SWF tags

| Profile | Inventory and implementation | Evidence and limits |
| --- | --- | --- |
| FWS and CWS with the AS3 flag | [AVM2 tag inventory by decimal ID](AVM2_SWF9_TAGS.md) · [Root and sprite admission](../src/swf/avm2_profile.cpp) | [Admission, frame and ABC checks](../tests/avm2_abc.cpp) · [Authored object links](../tests/avm2_linked_symbols.cpp). Rasterizer, fonts and codecs affect playback. Clip actions and button actions from AVM1 are outside this AVM2 profile. |
| FWS and CWS with the AS3 flag clear | [Native tag and action inventory](SWF8_ROADMAP.md) · [Container and document records](SWF_DOCUMENT_METADATA.md) | [SWF 9 version and execution tests](../tests/avm2_abc.cpp). The AS3 flag selects execution independently of compression. Legacy playback is covered by the native compatibility profile. |
| Mixed AVM1 and AVM2 movies | [Loader domains, replacement and cancellation](AVM2_SWF_LOADER.md) · [Shared asset library rules](SWF_IMPORT_ASSETS.md) | [AVM1 VFS replacement](../tests/styxrpc/avm2-movies.c) · [AVM2 streaming and teardown](../tests/avm2_loader_stream.cpp). Broader mixed loading and external SWFs remain release acceptance work. |

## ABC 46.16 instructions

The hexadecimal ranges are inclusive. Together they cover the 149 wire
opcodes in [the opcode declarations](../src/avm2/opcodes.hpp), including the
short local forms normalized by [the decoder](../src/avm2/instruction_decode.cpp).
Rewritten operations at and above `0x100` are internal. Interpreter and JIT
use the linked instruction plan. The checks below cover representative
paths in each family.

| Family | Wire IDs | Evidence and boundaries |
| --- | --- | --- |
| Control flow, exceptions and returns | `02`, `03`, `09`, `0c–1b`, `47–48` | [Branch targets, stack joins and budgets](../tests/avm2_abc.cpp) · [Typed and wildcard handlers](../tests/avm2_exceptions.cpp) · [Integer operands](#property-receivers-and-integer-operands) · [Typed returns](#typed-returns). Wider handler and type-join conformance remains open. |
| Operand stack, constants and locals | `08`, `20–21`, `24–2f`, `62–63`, `d0–d7` | [Bounds, signed literals and register tests](../tests/avm2_abc.cpp) · [Scalar playback](../tests/avm2_scalar.cpp). |
| Lexical scopes and activations | `1c–1d`, `30`, `57`, `5a`, `64–65`, `67` | [Scope joins and activation slots](../tests/avm2_abc.cpp) · [Primitive scopes and catchable errors](../tests/avm2_exceptions.cpp). [Scope entry](../src/avm2/execute.cpp) retains primitive values and raises TypeError for null and undefined. |
| Namespaces and E4X | `06–07`, `31`, `59`, `71–72`, `78` | [Default and computed namespace cases](../cmake/tests/Swf9Corpus.cmake) · [Namespace constants](#namespace-defaults) · [E4X behavior](AVM2_XML.md). `dxns` and `dxnslate` require the method flag. |
| Enumeration and membership | `1e–1f`, `23`, `32`, `b4` | [Property and prototype enumeration cases](../cmake/tests/Swf9Corpus.cmake) · [Enumeration and return references](#enumeration-and-return-references). |
| Calls, closures and construction | `40–42`, `44–46`, `49–4a`, `4c`, `4e–4f`, `58` | [Inheritance and initialization](../tests/avm2_inheritance.cpp) · [Closure and value capture](../tests/avm2_worker_values.cpp) · [Call and construction checks](#call-and-construction-checks). Early-bound `callmethod` (`43`) is outside the admitted set, as checked by the [ABC test](../tests/avm2_abc.cpp). |
| Traits, lookup and fixed slots | `04–05`, `5d–61`, `66`, `68`, `6a`, `6c–6f` | [Script order and fixed slots](../tests/avm2_script_traits.cpp) · [Fixed-slot receiver inference](../src/avm2/verify_types.cpp). Unsupported name forms and runtime dispatch depend on the linked trait. |
| Object and array literals | `55–56` | [Empty literals and verifier checks](../tests/avm2_abc.cpp) · [Object literal names](#object-literal-names) · [Dense array and authored receivers](../tests/avm2_array_members.cpp). |
| Type tests and conversions | `70`, `73–77`, `80–89`, `95–96`, `b1–b3` | [Scalar conversion](../tests/avm2_scalar.cpp) · [Authored reference types and built-in coercions](../cmake/tests/Swf9Corpus.cmake). |
| Arithmetic, comparison and bit operations | `90–94`, `97`, `a0–b0`, `c0–c7` | [Scalar traces and wrapping integer arithmetic](../tests/avm2_scalar.cpp). |
| Debug records | `ef–f1` | [Source coordinates, locals, breakpoints and stepping](../tests/avm2_source_debug.cpp). The verifier retains source metadata in the plan. |

### Enumeration and return references

`QName` enumerates `uri` and `localName` as names, with `localName` first
for values. `Namespace` enumerates `uri` before `prefix` in both forms.
Return coercion raises catchable `TypeError` 1034 within the returning method.
Independent films also verify bare returns, `int` with `instanceof`, and
enumeration of arrays, plain objects and arguments.
[Enumeration](../src/avm2/enumeration.cpp) · [Return handling](../src/avm2/execute.cpp) · [Pinned reference tests](../cmake/tests/Swf9Reference.cmake)

### Call and construction checks

The Flex Player 9 build of `class_supercalls_mismatched` checks exact
file-local names, unannotated setters, a captured function and the values
read and called through `super`. `class_supercalls_errors` checks distinct
base and derived slots, and errors for missing calls, reading a write-only
accessor and writing a read-only property. For the two `setsuper` writes to a constant and a getter,
the oracle uses error 1074 from the Adobe AVMplus interpreter.
[Flex source reference](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/class_supercalls_mismatched) · [Raw ABC reference](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/class_supercalls_errors) · [Adobe `setsuper`](https://github.com/adobe-flash/avmplus/blob/65a05927767f3735db37823eebf7d743531f5d37/core/MethodEnv.cpp#L1189)

Repeated `newclass` on one ABC descriptor retains the capture and exact base
of each class object. Instance, static and detached method calls use the
receiver's class environment. `callstatic` selects the first registered
environment. The independent movies verify captures `50` and `70`, then the
base calls `99` and `67`, in interpreter and JIT. Worker snapshots address
classes by descriptor and report [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) for alternate identities.
[Class token and capture](../src/avm2/class_token.inc) · [Capture reference](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/getouterscope_two_classobjects) · [Super call reference](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/supercall_two_classobjects)

In v0.2281, the constructor of a class with a directly initialized native
base can catch a null or undefined `constructsuper` receiver and report
`TypeError` 1009. A number's public constructor lookup can select a value
attached to `Number.prototype`. The reference covers a function, a number,
null and an absent property.
[Constructor receiver](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/constructsuper_null) · [Prototype lookup](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/constructprop_dynamic_primitive)

In v0.2280, a mismatched `super` receiver raises `TypeError` 1034 and a
missing receiver raises `TypeError` 1009 after coercion. Constructing an
authored interface raises `VerifyError` 1001 with its constructor name.
The independent references also cover construction through a bound method
and a call returning an authored instance.
[Reference collection](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2)

In v0.2262, direct calls and property calls that select a non-callable value
raise catchable TypeError 1006. A call to an unbound closure through `new`
uses the closure's current prototype and a fresh receiver. When the closure
returns an object or null, that becomes the result. A primitive return keeps
the allocated receiver. A thrown value propagates to the caller. Bound
methods raise TypeError 1064 when constructed. Values without a
construction path raise TypeError 1007.
[Call dispatch](../src/avm2/call_value.cpp) ·
[Closure construction](../src/avm2/function_constructor.cpp) ·
[Adobe AVMplus reference](https://github.com/adobe-flash/avmplus/blob/65a05927767f3735db37823eebf7d743531f5d37/core/FunctionClass.cpp#L138)

The two Flex variants run in interpreter and JIT. The traces verify direct,
named and computed calls, constructor arguments and captures, prototype
lookup, explicit returns and exceptions.
[Call fixture](../tests/fixtures/avm2/demo/Player9PrimitiveMembersMovie.as) ·
[Construction fixture](../tests/fixtures/avm2/demo/Player9ConstructorsMovie.as)

### Property receivers and integer operands

Array integer reads and writes with a statically qualified `MultinameL`
use indexed storage. Explicit runtime namespaces and lexical property
initialization use the qualified-name path. The raw ABC test reads an
existing element, writes another and checks the resulting length.
[Indexed Array regression](../tests/avm2_array_members.cpp)

v0.2263 raises TypeError 1009 for a null property receiver and 1010 for
an undefined receiver. A computed key is resolved first. Both Flex
variants verify named and computed reads, writes, calls, construction,
deletion and the QName path in interpreter and JIT.
[Property fixture](../tests/fixtures/avm2/demo/PropertyReceiverMovie.as) ·
[Receiver handling](../src/avm2/dynamic.cpp)

The verifier rejects an operand for `lookupswitch`, `hasnext`, `hasnext2`,
`nextname` or `nextvalue` when type flow excludes an ABC `int`.
The check uses the input state after branch and handler joins, including
the cursor register for `hasnext2`. Unresolved values still use runtime
checks. Rejection preserves the active movie.
[Type flow](../src/avm2/verify_types.cpp) ·
[Admission checks](../tests/avm2_exceptions.cpp) ·
[AVMplus verifier](https://github.com/adobe-flash/avmplus/blob/65a05927767f3735db37823eebf7d743531f5d37/core/Verifier.cpp)

The ABC, exception and background GC regressions pass in each of the
three Linux x86-64 profiles. The separate debugger fixture records three
stops in each engine. SWF 9 tests pass in all three profiles, with 254
tests in each font-enabled profile and 239 in the font-disabled profile.
[Source debugger check](AVM2_SOURCE_DEBUG.md)

### Object literal names

ABC `newobject` consumes alternating string names and values. The verifier
now checks every name after the type flow converges. It rejects a name whose
inferred kinds exclude `String`. The regression covers integer names in both
positions, a Boolean local reaching a catch block, and two names explicitly
converted to strings. Rejected films leave the active root in place.
[Type flow](../src/avm2/verify_types.cpp) · [Admission cases](../tests/avm2_exceptions.cpp) · [AVMplus verifier](https://github.com/adobe-flash/avmplus/blob/65a05927767f3735db37823eebf7d743531f5d37/core/Verifier.cpp)

In v0.2266 all three x86-64 profiles passed the ABC, exception and background
GC checks. They also passed 254, 254 and 239 SWF 9 tests respectively.

In v0.2268 the native AS3 compiler converts numeric literal keys to strings
before `newobject`. The Build and Debug fixture exercises identifier, quoted
and numeric names in the same object and reads each value in FlashVM.
Rebuild previously generated native movies that used numeric literal keys.
[ABC emission](../../fir/v1/compiler/abc_dynamic.inc) · [Project fixture](../tests/fixtures/avm2/project/DefaultsDocument.as3)

### Typed returns

In v0.2267 `returnvoid` uses `undefined` as its input to declared result
coercion. `returnvalue` uses its operand and is also valid in a method
declared `void`. Both engines produce `0` for `int` and `uint`, `NaN` for
`Number`, `false` for `Boolean`, `null` for `String` and `undefined` for `void`
when executing the corresponding returns in the SWF 9 regression.
[Playback cases](../tests/avm2_exceptions.cpp) · [Shared execution](../src/avm2/execute.cpp) · [AVM2 Overview, page 98](https://jmendeth.com/snapshot/4d9475cfb10af8142e331551dc9b91e1217dc8c6/media/2014-05-17-reverse-engineering-flash/avm2overview.pdf#page=98)

### Namespace defaults

In v0.2269, all seven ABC namespace default kinds select the same
namespace pool. The referenced entry supplies the URI. An eager script
test reads two `Namespace` constants that address one package-internal
entry with different kinds. The test passes in the interpreter and JIT.
The independent `doabc_is_eager` film prints `Success!` in both engines
after adding a terminating End tag and updating the container length.
[Default value decoder](../src/avm2/constants.cpp) · [Script trait tests](../tests/avm2_script_traits.cpp) · [AVMplus default values](https://github.com/adobe-flash/avmplus/blob/65a05927767f3735db37823eebf7d743531f5d37/core/PoolObject.cpp) · [Independent SWF 9](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/doabc_is_eager)

### Outer scope indices

In ordinary lexical scope, an explicit coercion to an authored class can
hide subclass-only traits from name lookup. The verifier narrows lookup for
a linked script name when the innermost known scope type declares no matching
trait. The `scope_optimizations` reference checks lookup before and after the
coercion. Its document constructor uses a direct native `Sprite` base, which
is initialized when the player creates the display object.
[Scope type reference](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/scope_optimizations)

Script initializers can capture a closure after explicitly pushing their
implicit global. The verifier allows one repeated global at that entry
point. Runtime capture confirms that both positions hold the same object.
The independent `with` film runs direct and captured lookups on `Math`
and an object with a dynamic field.
[Reference film](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/with)

`getouterscope` addresses the lexical positions in a class method. When
the script's implicit global is also its first pushed scope, one global
position precedes the base-class objects. The runtime keeps the capture
layout required by closures compiled with padded scope depths. The
independent SWF traces the global and the ordered class objects from
`Object` to `MovieClip`.
[Outer scope read](../src/avm2/execute.cpp#L176) · [Reference film](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/getouterscope)

### Exception reachability

An incompatible write to an ABC typed catch cell raises a catchable
`TypeError` with ID 1034. The regression uses a handler typed as `Error`
and writes a string to its slot.

In v0.2277, ordinary stack, register and scope operations that cannot throw
an ActionScript exception leave the handler's input state unchanged.
An inert protected instruction therefore needs no catch operand.
A switch selector whose known predecessors supply `int` and `Boolean`
requires an explicit conversion. The tests also exercise a selector read
in a catch after its local register has been assigned an `int`.
[Control flow](../src/avm2/verify.cpp#L77) · [Types](../src/avm2/verify_types.cpp) · [Exception and join regressions](../tests/avm2_exceptions.cpp)

Since v0.2275 the depth verifier requires room for the catch operand when the
handler acquires an incoming edge. An ABC method can declare a zero-depth
operand stack when it returns before a protected range. The regression loads
the same method with both zero and nonzero limits.
[Control-flow verification](../src/avm2/verify.cpp#L77) · [Regression test](../tests/avm2_exceptions.cpp#L302)

The depth verifier joins a catch entry after it reaches a protected instruction.
This gives the depth and type verifiers the same source of exception edges.
A regression checks a method that returns before its protected range. The
Ruffle `verify_unreachable_exception` fixture runs in both engines with the
original decompressed body in a SWF 9 container. [Exception tests](../tests/avm2_exceptions.cpp) · [Reference fixture](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/verify_unreachable_exception)

## Player 9 API

[The SDK checker](../scripts/check_swf9_definitions.py) writes
`player9-members.tsv` from the exact Player 9 SWC. The declaration key
contains the definition, side, kind, member name and namespace. The
[behavior map](../scripts/swf9_behavior_cases.py) selects playback cases.
[The summary](../scripts/summarize_swf9_members.py) combines this TSV with
JUnit results and distinguishes failures, skipped checks and absent
checks. [Reproduction and the three x86-64 results](SWF9_COMPLETION.md#v02259)
show 2,179 declarations with passing checks in both font-enabled profiles.
The corpus checks [HTML image layout and pixels](AVM2_TEXT_REFLECTION.md#image-positions-in-html-text).
The native and SDL tests cover [IME composition](FVM_INPUT_DISPATCH_COMPOSITION.md).
Physical input and the remaining scenarios are listed in the
[playback checklist](SWF9_COMPLETION.md#3-complete-swf-9-playback-and-player-9-apis).

## FlashVM extensions

| Entry points | Implementation and evidence | Remaining coverage |
| --- | --- | --- |
| `flashvm.Async`, `Task`, `TaskResult` | [AVM2 name binding](../src/avm2/builtin_names.cpp) · [Task guide](ASINC_RUN.md#as3-in-swf-9) · [Worker domains and returned graphs](../tests/avm2_worker_domains.cpp) · [Paired source `asinc`](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) | Wider capture, cancellation and completion cases. |
| `flashvm.Ref` | [Live reference contracts and paired checks](AS_VARIABLE_REFS.md#as3-in-swf-9) · [Worker value exchange](../tests/avm2_worker_values.cpp) | Implicit lexical and typed field targets, rebinding and lifetime across transports. |
| `flashvm.Channel`, `Mutex`, `Table` | [Extension contracts](ACTIONSCRIPT_EXTENSIONS.md) · [Named channel test](../tests/avm2_styx_channels.cpp) · [Paired C SDK and Dis fixtures](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md) | Check resource cleanup, nested references and cancellation across all intended execution profiles. |
| UniBus and StyxRPC | [Host bridge profile](STYX_RPC.md) · [Paired C SDK and Dis integration](../../lib/styxrpc/cmake/DisvmTests.cmake) | Bridged cases require StyxRPC. Remote task failure, denied access and connection loss remain release scenarios. |

Record differences by fixture, engine and profile. Add new evidence to the
relevant inventory and update the
[release checklist](SWF9_COMPLETION.md#remaining-work-in-order).

[FP13–20 static SDK comparison](SWF28_SUBSET.md#targets) reuses the ABC reader. The SWF9 check still requires a SWF9 library.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
