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

## Constructs and lookup

| AS3 construct | Behavior in this profile |
| --- | --- |
| `new Derived(args)` | Creates the receiver and its fixed fields for the whole ancestry. The declared constructor starts with its own scope. `super(args)` invokes the immediate base constructor on the same receiver. Every path returning normally must call its base once. |
| `base.method(args)` | Dispatches to the instance's most-derived matching method. Its body runs with the declaring class's lexical scope and the original receiver. |
| `super.method(args)` | Starts lookup at the base of the class declaring the running method. |
| `target.level` and `target.level = value` | Read or write a fixed slot or invoke an accessor. A class can override one accessor and inherit the other. The same read and write operations through `super` start at the lexical base. |
| `var item:Base` and typed arguments and returns | Accept a compatible derived instance or null. A required coercion to an incompatible class fails. |
| `item is Derived` and `item as Derived` | Test membership in an authored class. `as` retains compatible references and yields null for incompatible ones. |

Private members use their declaring namespace and stay separate when a
subclass uses the same spelling. A protected name follows its lineage,
including a virtual override declared in the subclass's protected
namespace. Public and package namespace identities follow the same domain
linker. [Class lookup](../src/avm2/class_layout.cpp)

The verifier rejects cyclic ancestry, a subclass of a final class,
invalid method or accessor overrides and mismatched `super()` arity.
A bad declaration is rejected before the new SWF is published. Authored
classes have a bounded ancestry and native clip constructors share the
existing playback work budget. [Instance trait validation](../src/avm2/instance_link.cpp) ·
[Bytecode verification](../src/avm2/verify.cpp)

The interpreter and the JIT use the same C call adapters for constructors,
property lookup and coercions. Class scopes, receiver fields and values on
the operand stack participate in FlashVM's background collector. A live
base-typed reference keeps the derived instance reachable across collection.
[Instruction adapters](../src/avm2/handlers.cpp) · [Domain roots](../src/avm2/domain_resource.cpp)

The roadmap tracks interfaces, static members, dynamic traits and general
callable values beyond this fixed instance profile. [Remaining AVM2 work](AVM2_ROADMAP.md)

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
