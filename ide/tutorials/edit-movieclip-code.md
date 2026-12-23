# Edit a MovieClip's ActionScript

1. Choose **Files → SVG**, draw a rectangle and select it.
2. Right-click the shape and choose **Edit AS2**. The IDE creates a MovieClip and opens its first-frame script. Paste both lines.

```actionscript
this._rotation = 30;
trace("MovieClip AS2: 30");
```

For **Edit AS3**, use this version.

```actionscript
this.rotation = 30;
trace("MovieClip AS3: 30");
```

Select a code block and press **Ctrl+C**. Use **›** to continue to testing.

<!-- pagebreak -->

## Test and save

3. In the code window, choose **File → Apply and test**. The rectangle rotates by 30° in **Movie Preview** and the `trace` message appears in **Output**. If the compiler marks an error, check the script window's language and the property name on the first line.
4. Return to the scene and choose **File → Save SVG**. Reopen the SVG and run the test again. Use the same clip's context menu to reopen its code.

`this` is the MovieClip instance. The property sets its angle in degrees, and `trace` confirms that the first-frame script ran.

[MovieClip script and linkage guide](../MOVIECLIP-AUTHORING.md)

[Русский](edit-movieclip-code.ru.md) · [All lessons](README.md)

<!-- pagebreak -->

## What the AS2 test looks like

![A separate AS2 editor for MovieClip1](images/edit-movieclip-code.svg)

The clip on the right shows the result of running its first-frame script.

The AS2 desktop labels the context menu item **Редактор кода AS2**.
