# Function.call

[Русский](../ru/Function.call.md)

Invoke the function with an explicit receiver and separately supplied arguments.

## Syntax

```actionscript
call(thisObject:Object, [...parameters]):Object
```

## Parameters

- `thisObject` — Object used as this while the function runs.
- `parameters` — Optional positional arguments passed in order.

## Result and behavior

Returns the callback result. FlashVM propagates its exceptions.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var state = new Object();
state.base = 40;
var addToBase = function(delta) { return this.base + delta; };
trace(addToBase.call(state, 2)); // 42
```

## See also

[Function](Function.md) · [Function.apply](Function.apply.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_FUNCTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Function.html#call%28%29)
