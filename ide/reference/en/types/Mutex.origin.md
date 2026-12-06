# Mutex.origin

[Русский](../../ru/types/Mutex.origin.md)

Read the origin of the native synchronization resource.

## Syntax

```actionscript
guard.origin:Object
```

## Result and errors

Read-only property. A local creator sees the string `"this"`. Another local context sees the numeric ID of the creator, as returned by [thread.id()](../thread.id.md). A remote proxy reports its endpoint address when provided by the binding.

## Availability

FlashVM extension for AS1/AS2. DisVM is optional. C embedders install the worker and channel namespaces with `fvm_extensions_install`.

[Mutex.state](Mutex.state.md) · [mutex.list](../mutex.list.md) · [Implementation](../../../../flashVM/src/capi/extensions_c.cpp)
