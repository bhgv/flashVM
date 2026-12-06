# channel.ref

[Русский](../ru/channel.ref.md)

Create a live reference to a private value cell or an existing own slot of an object.

## Syntax

```actionscript
channel.ref(value:Object):Object
channel.ref(owner:Object, key:Object):Object
```

## Parameters

- `value` — Value saved in a private cell. This single-argument form does not capture a variable’s name. The AS2 View `ref variable` expression captures its binding instead.
- `owner, key` — Object and own property name or valid existing index. They select one slot at capture time. The reference keeps its owner reachable.

## Result and errors

Returns an opaque reference for a same-context reference queue or a compatible Styx binding. A missing own slot or invalid owner fails. Passing a value through an ordinary memory channel selects its snapshot semantics. Replacing a local variable holding a received reference changes that variable’s binding.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

The received reference reads the original value `42`.

```actionscript
var cell = [];
cell.count = 42;
var port = channel.create("ref", 1);
port.send(channel.ref(cell, "count"));
var value = port.recv();
trace(value);
port.close();
```

[channel.create](channel.create.md) · [Provider guide](../../../flashVM/doc/AS_VARIABLE_REFS.md) · [Implementation](../../../flashVM/src/capi/variable_refs.cpp)
