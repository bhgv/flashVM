# Object.prototype.isPrototypeOf in AS3

[Русский](AVM2_IS_PROTOTYPE_OF.ru.md) · [AS3 inheritance](AVM2_INHERITANCE.md)

```actionscript
prototype.isPrototypeOf(candidate):Boolean
```

The receiver is the object to find among the candidate's prototypes.
The optional `candidate` accepts any AS3 value and defaults to `undefined`.
The result is `true` when the receiver occurs in the candidate's prototype
chain. An identical receiver and candidate return `false`, as do `null`
and `undefined`. `Object.prototype` also matches non-null primitive
values. Passing more than one argument raises `ArgumentError` #1063.

The method is synchronous and leaves the receiver and candidate unchanged.
FlashVM v0.2197 supports native prototype links, Array, XML, XMLList and
the prototype chain of authored classes in AVM2. Each authored class
returns the same prototype object on successive `prototype` reads.
Both FlashVM engines use the same test for membership.
[Method dispatch](../src/avm2/object_properties.cpp) · [Prototype lookup](../src/avm2/native_prototypes.cpp)

## Example

Put these lines in the constructor of an AS3 document class and run the
movie. The first call finds `Array.prototype` in the array's chain.
The second call returns `false` because an empty object derives directly
from `Object.prototype`.

```actionscript
var arrayPrototype:* = Array.prototype;
trace(arrayPrototype.isPrototypeOf([3]));
trace(arrayPrototype.isPrototypeOf({}));
```

[Movie source](../tests/fixtures/avm2/demo/PrototypeMembershipMovie.as) · [Adobe trace](../tests/fixtures/avm2/demo/prototype-membership.txt)
