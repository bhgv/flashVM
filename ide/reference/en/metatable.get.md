# metatable.get

[Русский](../ru/metatable.get.md)

Read the metatable attached to one primitive or object value.

## Syntax

```actionscript
metatable.get(value:Object):Object
```

## Parameters

- `value` — The value whose attachment you want to inspect.

## Result and errors

Returns the table object in the same context or `undefined` when there is no attachment. This operation does not copy the table.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

## Example

Clearing the metadata makes the lookup return `undefined`.

```actionscript
var style = [];
style.unit = "px";
var value = metatable.attach("42", style);
value = metatable.attach(value, null);
trace(metatable.get(value));
```

[metatable.attach](metatable.attach.md) · [Provider guide](../../../flashVM/doc/FILE_CHANNELS.md) · [Implementation](../../../flashVM/src/capi/extensions_c.cpp)
