# Custom cursor snapshots from C90

[Русский](README.ru.md) · [API](../../../include/flashvm/cursor_image.h) · [Source](main.c)

Register two small straight-RGBA8 frames, then overwrite the caller-owned input
buffer. Read the selected metadata and copy a frame by its immutable revision.
The program checks the copied pixels, UTF-16-equivalent names, names with an
embedded zero byte, context isolation, invalid replacement rollback, GC,
stale revision rejection and AUTO after unregistering an active name.

From a build directory with examples and tests:

```sh
cmake --build . --target flashvm_examples_embedding_cursor_image_main
ctest -R '^flashvm_examples_embedding_cursor_image_main$' -V
```

This example does not need SDL, graphics, FFmpeg or a physical cursor. A host
may implement its own presentation from these snapshots. It declares actual
custom native cursor capability separately. No images or generated films
are checked into Git.
