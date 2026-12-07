# getTimer

[Русский](../ru/getTimer.md)

Return the movie's elapsed time in milliseconds. Use differences between readings to measure short intervals.

## Syntax

```actionscript
getTimer() : Number
```

## Availability

- Classic Flash Player 4–8 in the AVM1 reference range.
- FlashVM supports this standard API in SWF 4 through 8. The implementation is shared by the standalone and DisVM-paired players. FlashVM implementation was introduced in [0.620](../../../flashVM/doc/GET_TIMER.md).

## Example

```actionscript
var start = getTimer();
this.onMouseDown = function() {
    trace(getTimer() - start);
};
```

## See also

[setTimeout](../../../flashVM/doc/TIMERS.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/global_functions.html#getTimer%28%29)
