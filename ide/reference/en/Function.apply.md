# Function.apply

[Русский](../ru/Function.apply.md)

Invoke the function with an explicit receiver and argument array. Use call when the arguments are already known individually.

## Syntax

```actionscript
apply(thisObject:Object, [argArray:Array]):Object
```

## Parameters

- `thisObject` — Object used as this while the function runs.
- `argArray` — Optional ordered array of arguments. A missing array supplies zero arguments.

## Result and behavior

Returns the value produced by the function. FlashVM handles holes as undefined arguments.

## Availability

- Classic Flash Player 6–8 in the AVM1 reference range.
- Works in the FlashVM standard library in standalone and DisVM-paired playback.

## Example

```actionscript
var state = new Object();
state.scale = 6;
var scaled = function(n) { return n * this.scale; };
trace(scaled.apply(state, [7])); // 42
```

## See also

[Function](Function.md) · [Function.call](Function.call.md) · [FlashVM implementation guide](../../../flashVM/doc/AVM1_FUNCTIONS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Function.html#apply%28%29)
