# Async.wait

[Русский](../ru/Async.wait.md)

Sleep an executing asinc task until its captured bindings receive a notification.

## Syntax

```actionscript
Async.wait():Void
```

## Contract

Takes no arguments. A single wake can represent several publications, so check the captured condition again. The owner continues its event loop. Cancellation or a capture conflict interrupts the wait with an error.

## Availability

FlashVM extension · AS2 asinc compiler and scheduler · DisVM optional

## Example

```actionscript
var command = "";
var task = asinc {
    while (!command) {
        var changed = Async.wait();
    }
    return command;
};
command = "commit";
```

[Provider guide](../../../flashVM/doc/ASINC_WAIT.md)
