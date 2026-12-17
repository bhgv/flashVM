# Authored classes and inheritance in AVM2

[Русский](AVM2_INHERITANCE.ru.md) · [AVM2 roadmap](AVM2_ROADMAP.md#3-language-semantics-and-bytecode-verification)

FlashVM v0.2067 links authored AS3 classes within each SWF domain. An
authored class can derive from another one in the same or a different
`DoABC` block in that domain. Supported native ancestors are `Object`,
`Sprite` and `MovieClip`. Ordinary objects keep their fields in a
managed object. Display classes keep per-instance fields on the existing
native clip. A class linked to a SWF sprite through `SymbolClass` gets
that sprite's dictionary and timeline. [Class linker](../src/avm2/class_link.cpp) ·
[Instance storage](../src/avm2/instance.cpp)

## Native event bases

Since v0.2231, a subclass of a supported native `Event` class or
`EventDispatcher` initializes the native state through `super()`. Authored
fields keep their own managed storage. Overriding a native method or
accessor requires its Player 9 signature. For `ProgressEvent`, both
`bytesLoaded` and `bytesTotal` are `uint` in this profile.

When a dispatcher receives an event with a target, it calls the author's
`clone()` override and delivers its result. Override `clone()` to construct
another instance of the authored class and carry its fields into that
instance. An inherited native `clone()` produces the corresponding native
event. `super` accesses native fields or methods on the same receiver.
An `IEventDispatcher` reference dispatches to authored method overrides.

In v0.2234 the compiler checks the exact Player 9 accessor types and
allows subclasses to override the getter and setter at different levels.
Literal and computed names retain the inherited side. A lexical `super`
call uses the nearest implementation of that side. The compiler rejects
a setter override for a getter-only property. `AsyncErrorEvent.error`,
`NetFilterEvent.header` and `NetFilterEvent.data` are readable and writable slots.

As of v0.2233 the compiler accepts 22 native flash.events bases including
EventDispatcher. Scope order follows the native ancestry, for example
`Object → Event → TextEvent → ErrorEvent → IOErrorEvent`.
A project call accepts up to 11 arguments. A function declaration still
accepts eight fixed parameters.

In v0.2232 Dis IDE Build and Debug accept the bases `Event`, `ProgressEvent`,
`EventDispatcher`, `TimerEvent` and `FocusEvent`. A project can call a public
method on a local as a statement, for example `event.preventDefault();`.
The operators `===` and `!==` compare without converting operand types.
[Flex playback](../tests/fixtures/avm2/demo/EventSubclassMovie.as) ·
[Dis IDE project](../tests/fixtures/avm2/project/inheritance/EventDocument.as3) ·
[Native signatures](../src/avm2/event_members.cpp) ·
[Instance storage](../src/avm2/instance_storage.inc)

## Bases from another SWF

Starting in v0.2209, load the base SWF into an `ApplicationDomain` visible
to the derived SWF. Loader verifies the public class definition before
attaching the derived movie. The derived instance retains the original
base definition and a field table for each declaring plan. Public virtual
calls from the base code dispatch on the derived instance. A call through
`super` starts with the immediate base and keeps the receiver.

Public and protected overrides check the method kind, finality, arity,
optional and rest parameters, and signature types. Types may be built in,
defined in the base SWF or imported from a third SWF. For an imported type,
the linker resolves the definition from each declaration's application domain
and compares the declaring plan and class index.
[Class linking](../src/avm2/external_classes.cpp) · [Loader domain selection](AVM2_SWF_LOADER.md#explicit-application-domain)

Since v0.2210, a statically linked protected name can refer to an ancestor in
another SWF. Lookup checks the caller's lexical ancestry and the receiver's
class. Virtual dispatch starts at the receiver's actual class. Protected
`super` reads, writes and calls start at the immediate lexical parent.
Inherited protected fields keep the declaring SWF's storage.
[Protected member lookup](../src/avm2/class_layout.cpp) · [Instance dispatch](../src/avm2/instance_access.cpp)

Since v0.2211, a computed name can select a protected instance trait through
a verified ABC namespace set, runtime Namespace or QName. The Namespace keeps
the declaring class identity. The caller must still have lexical access to
that class and use a receiver in the applicable lineage. A public Namespace
with the same URI has its own identity. The runtime keeps the same lookup
start for virtual dispatch and `super` as for statically linked names.
[Runtime resolution](../src/avm2/runtime_traits.cpp) · [ABC playback](../tests/avm2_protected_names.cpp)

## Constructs and lookup

| AS3 construct | Behavior in this profile |
| --- | --- |
| `new Derived(args)` | Creates the receiver and its fixed fields for the whole ancestry. The declared constructor starts with its own scope. `super(args)` invokes the immediate base constructor on the same receiver. Every path returning normally must call its base once. |
| `base.method(args)` | Dispatches to the instance's most-derived matching method. Its body runs with the declaring class's lexical scope and the original receiver. |
| `super.method(args)` | Starts lookup at the base of the class declaring the running method. |
| `super.space::name` and `super.space::[key]` | Resolve a runtime Namespace and optional computed name from the lexical base. Reads, writes and calls keep the original receiver. |
| `target.level` and `target.level = value` | Read or write a fixed slot or invoke an accessor. A class can override one accessor and inherit the other. The same read and write operations through `super` start at the lexical base. |
| `var item:Base` and typed arguments and returns | Accept a compatible derived instance or null. A required coercion to an incompatible class fails. |
| `item is Derived` and `item as Derived` | Test membership in an authored or supported native type. `as` retains compatible values and yields null for incompatible ones. |
| `item instanceof Derived` | Test class ancestry or the constructor's prototype chain. An interface token yields false. |

Private members use their declaring namespace and stay separate when a
subclass uses the same spelling. A protected name follows its lineage,
including a virtual override declared in the subclass's protected
namespace. Public and package namespace identities follow the same domain
linker. [Class lookup](../src/avm2/class_layout.cpp)

The verifier rejects cyclic ancestry, a subclass of a final class,
invalid method or accessor overrides and mismatched `super()` arity.
A bad declaration is rejected before the new SWF is published. Authored
classes have a bounded ancestry and native clip constructors share the
existing playback work budget. [Instance trait validation](../src/avm2/class_members.cpp) ·
[Bytecode verification](../src/avm2/verify.cpp)

The interpreter and the JIT use the same C call adapters for constructors,
property lookup and coercions. Class scopes, receiver fields and values on
the operand stack participate in FlashVM's background collector. A live
base-typed reference keeps the derived instance reachable across collection.
[Instruction adapters](../src/avm2/handlers.cpp) · [Domain roots](../src/avm2/domain_resource.cpp)

`instanceof` accepts a class or function on the right. Other operands
there raise TypeError #1040. On the left, null yields false and undefined
raises TypeError #1010. Number values use Number's prototype, including
integer-valued numbers. Authored class and interface values use the text
form `[class LocalName]` during default string conversion. AS3 can read
prototype objects for authored classes and test their ancestry.
[Object.prototype.isPrototypeOf](AVM2_IS_PROTOTYPE_OF.md)
[Prototype test](../tests/fixtures/avm2/demo/PrototypeMovie.as) · [Runtime checks](../src/avm2/instance.cpp)

## Interfaces

FlashVM v0.2095 resolves authored interfaces declared with `interface`,
`extends` and `implements`, including definitions in separate `DoABC` blocks.
A subclass keeps the interfaces of its base, and an interface can inherit
from several interfaces. Two paths to the same parent share one membership.

`is`, `as` and coercions of fields, arguments and results consult the declared
interface set of the instance. A class with the same method names needs an
`implements` declaration in its ancestry to match. For each required method,
getter or setter, the linker checks the signature and resolves the exact
interface name or its public implementation. Calls and extracted methods keep
the original receiver and select the most-derived implementation.
[Interface linker](../src/avm2/interface_link.cpp) ·
[Runtime lookup](../src/avm2/class_layout.cpp)

Since v0.2210, a class can implement an interface from another SWF and an
interface can extend an interface exported by another SWF. Loader verifies
visible definitions and their transitive requirements before publication.
Imported requirements bind to verified public methods and accessors.
`is`, `as` and coercions use the original interface identity. A qualified
interface call from another SWF resolves its namespace kind and URI, then
dispatches to the implementation on the original instance.
[Imported interface linker](../src/avm2/foreign_interfaces.cpp) ·
[Imported interface lookup](../src/avm2/foreign_interface_access.cpp)

Interfaces have class values for type tests and casts. Creating an
instance of an interface is an error. Cycles, invalid class and interface links,
repeated direct declarations and incompatible implementations are rejected
before replacing the movie. Interfaces supplied by the Flash Player API,
static traits on interfaces and dynamic instance traits are tracked in the roadmap.
[Remaining AVM2 work](AVM2_ROADMAP.md)

## Static members

FlashVM v0.2097 binds declared static variables, constants, methods, getters
and setters from the ABC `class_info` trait table. Each SWF domain has its own
class objects and their fields. A qualified access such as `Base.total`
looks up a member on the exact class object. Unqualified names inside a
derived method can resolve through base class objects in its lexical scope.
A protected static name retains this access across ABC blocks and packages.
[Member linker](../src/avm2/class_members.cpp) ·
[Lookup](../src/avm2/class_layout.cpp)

Static fields use the declared type and default. A static constant is set
once in the initializer or gets its explicit ABC default. The initializer can
call its own static methods and construct its own class. If the initializer
throws, its script has run and the class slot stays unpublished. A subsequent
reference reads the existing script global. Duplicate traits, slot IDs and
invalid accessor declarations are rejected during linking.
[Class initialization](../src/avm2/class_runtime.cpp) ·
[Global initialization](../src/avm2/script.cpp)

A public static member can be read or written with a computed key. Extracting
a static method produces a `Function` bound to the declaring class object.
`flashvm.Async.post` invokes that function on the owning context. Static
fields can hold a `Ref` or `Channel` across that callback. The paired test
reads a Limbo cell through its original lease, writes to it and sends the
lease back after scheduling on FlashVM.
[Bound methods](../src/avm2/bound_method.cpp) ·
[Paired fixture](../../lib/styxrpc/tests/flashvm/fixtures/avm2/README.md#static-callback-fixture)

## Reproduce the test

Build `flashvm_tests_avm2_inheritance` with `FVM_BUILD_TESTS=ON` and run
`ctest -R avm2_inheritance --output-on-failure` in the build directory.
The test exercises the same Flex source in a single ABC block and across
five blocks. It also places a two-frame sprite bound to the derived class.
The document prints `first 11 42 29` after a constructor call, a virtual
method call and an inherited property access. A separate ordinary object
prints `plain 112 22 true null` after invoking an inherited setter, a
virtual method and a typed reference test.
[Flex sources and commands](../tests/fixtures/avm2/README.md#build-inheritance-fixtures) ·
[Inheritance tests](../tests/avm2_inheritance.cpp)

Run `ctest -R '^flashvm_swf9_SharedLoaderDomain_' --output-on-failure` with
the source-built SWF 9 fixtures to exercise two independently compiled movies.
The test checks rejection in an isolated domain, superclass arguments, public
and protected overrides and accessors, inherited protected fields, base-class
conversions, and a call after unloading the original base SWF.
[Expected trace](../tests/fixtures/avm2/demo/shared-loader-domain.txt)

Build `flashvm_tests_avm2_interfaces` and run `ctest -R avm2_interfaces`.
Two Flex SWF 9 movies exercise interface inheritance, a virtual call and an
extracted method, getter and setter dispatch, typed arguments and casts.
Five invalid declarations are rejected while the current movie stays loaded.
[Interface fixtures](../tests/fixtures/avm2/README.md#build-interface-fixtures) ·
[Playback test](../tests/avm2_interfaces.cpp)

Build `flashvm_tests_avm2_statics` and run `ctest -R avm2_statics` for the
in-memory ABC test. It exercises numeric class slots and rejects five
malformed trait declarations and three invalid attempts to write a const.
The same executable accepts locally generated Flex movies.
[Static member test sources](../tests/fixtures/avm2/README.md#build-static-member-tests)
