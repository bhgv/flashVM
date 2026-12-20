# Import an image

[Русский](LIBRARY-IMPORT.ru.md) · [Editor](README.md) · [Place from Library](LIBRARY-PLACE.md)

Open the root timeline. For a plain SVG, first use **Scene → Movie → Create timeline**.
Choose a visible, unlocked layer and pause playback. Use **Scene → Library →
Import Image** or **File → Import Image** on the right shelf. Enter a workspace
path such as `/sprite.png`.

The [same decoders used by FlashVM](../../flashVM/doc/BITMAPDATA_DECODEIMAGE.md)
verify the whole PNG, JPEG or single-frame GIF. The file can occupy up to 192 KiB
and decode to at most 1,048,576 pixels, with sides no greater than 2880 pixels.
The scene library has 16 definition slots shared by all resource types.

Import embeds the file as a bitmap resource and places an instance at (70, 70).
It fits inside 420 × 300 without upscaling. The revision, frame and layer must
still match the open dialog. If they changed, reopen it. When a file cannot
be decoded, the dialog remains open so you can change the path or cancel.

Undo removes both the instance and its definition. Redo restores both. Save
the SVG to persist the embedded resource, or use the library to place it again.
[Import implementation](../dis/app/desktop-image-import.b)
