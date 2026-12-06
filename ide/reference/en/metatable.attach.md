# metatable.attach

[Русский](../ru/metatable.attach.md)

Associate a value with a metatable from this context.

## Syntax

```actionscript
metatable.attach(value:Object, table:Object):Object
metatable.attach(value:Object, null):Object
```

## Parameters

- `value` — Primitive or object getting the metadata.
- `table` — A same-context object. Use `null` or `undefined` to clear the association.

## Result and errors

Returns the input value with the new metadata. Assign that result when attaching to a primitive. All aliases of an object see the updated metadata. Invalid table values and tables owned by another context fail.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Prints `px` from the primitive’s attached table.

```actionscript
var style = [];
style.unit = "px";
var value = metatable.attach(42, style);
var meta = metatable.get(value);
trace(meta.unit);
```

[metatable.get](metatable.get.md) · [metatable](metatable.md) · [Provider guide](../../../flashVM/doc/FILE_CHANNELS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
