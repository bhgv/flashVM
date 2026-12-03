# Set the ID for attachMovie

[Русский](link-movieclip.ru.md) · [All lessons](README.md)

Choose the MovieClip in **Library** and open its **ID** field.

![The ID field supplies the first attachMovie argument](images/link-movieclip.svg)

1. Enter a unique linkage ID such as `BadgeLink` and press Enter. Letter case matters.
2. In a scene frame script, use `var badge = this.attachMovie("BadgeLink", "badge", this.getNextHighestDepth());`.
3. Run **Test** or export a SWF. The new instance is named `badge` and executes its own script.

[Attach code to a frame](edit-frame-as2.md) · [MovieClip linkage guide](../MOVIECLIP-AUTHORING.md)
