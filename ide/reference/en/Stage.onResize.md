# Stage.onResize

[Русский](../ru/Stage.onResize.md)

Handle a change in the host viewport while [Stage.scaleMode](Stage.scaleMode.md) is `noScale`. Place the method on a listener object registered with [Stage.addListener](Stage.addListener.md).

## Syntax

```actionscript
listener.onResize = function() { /* lay out the scene */ };
```

The callback takes no parameters. Read [Stage.width](Stage.width.md) and [Stage.height](Stage.height.md) inside it to get the updated dimensions. The first size supplied by the host initializes the viewport. Subsequent changes trigger the callback. Use [Stage.removeListener](Stage.removeListener.md) to unsubscribe.

## Availability

- Flash Player 6–8 in the AVM1 reference range.
- FlashVM 0.2011 and later, standalone and paired with DisVM. Delivery requires a host that reports viewport changes.

## Example

```actionscript
Stage.scaleMode = "noScale";
Stage.align = "TL";
var layout = new Object();
layout.onResize = function() {
    trace(Stage.width + " x " + Stage.height);
};
Stage.addListener(layout);
layout.onResize();
```

Resize the player window to see the new dimensions. Calling the method once after registration also prints the initial size.

## See also

[Stage](Stage.md) · [Stage.removeListener](Stage.removeListener.md) · [Classic ActionScript reference](https://open-flash.github.io/mirrors/as2-language-reference/Stage.html#onResize)
