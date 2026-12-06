# trace

[Русский](../ru/trace.md)

Write values to the debug output of an ActionScript 3 application.

## Syntax

```actionscript
trace(...arguments):void
```

## Parameters

- `...arguments` — A comma-separated list of values. Each item is converted to a string using its type’s conversion, such as `toString()` for an object.

## Result and errors

Returns `void`. The debug runtime decides where the message goes. In authoring tools, use the Output panel for the running movie. A debug player can instead log the message to a file according to its configuration.

## Availability

ActionScript 3 in a debug-capable Flash Player or AIR runtime. AIR supports it from version 1.0. DesktopIDE provides this AS3 reference while its AVM1 player executes AS1/AS2.

## Example

The AS3 debug output shows `total 42`.

```actionscript
var total:int = 42;
trace("total", total);
```

[Official reference](https://airsdk.dev/reference/actionscript/3.0/package.html#trace%28%29)
