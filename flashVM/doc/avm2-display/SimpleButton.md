# SimpleButton

[Русский](SimpleButton.ru.md) · [AVM2 display](README.md)

```actionscript
new SimpleButton(upState:DisplayObject = null, overState:DisplayObject = null,
                 downState:DisplayObject = null, hitTestState:DisplayObject = null)
```

Create a detached interactive display object. The first three arguments
supply the artwork at rest, over the hit area and during a press. The
fourth supplies geometry for Stage input, in the button's local coordinates.
When this argument is null, Stage input skips the button. The geometry can be
shared with a visual state.

The properties `upState`, `overState`, `downState` and `hitTestState` return
the same objects passed to the constructor or assigned later. Assign null
to clear a state. The visible object uses the button as its native parent in
SWF 9. A distinct hit object remains outside the painted tree. Changing the
active state updates the display list synchronously. Invalid operand types
raise TypeError. An ancestor or the Stage raises ArgumentError.

```actionscript
var button:SimpleButton = new SimpleButton(idle, hover, pressed, hit);
addChild(button);
```

A subclass can call the base constructor in a movie built without a
dictionary binding. A subclass linked to an authored DefineButton2 retains
the existing SWF states when it calls `super()`. Script access to those
authored states remains outside this implementation.

[AVM2 constructor and properties](../../src/avm2/simple_button.cpp) ·
[State projection and hit testing](../../src/standard/movieclip_button_states.cpp) ·
[SWF 9 regression](../../tests/avm2_simple_button.cpp)
