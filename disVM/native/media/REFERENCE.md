# PCM provider API

[Русский](REFERENCE.ru.md) · [Overview / Обзор](README.md)

- [dvm_pcm_valid](reference/dvm_pcm_valid.md) — Validate exact PCM geometry before opening.
- [dvm_pcm_open](reference/dvm_pcm_open.md) — Create a one-direction byte stream.
- [dvm_pcm_recv](reference/dvm_pcm_recv.md) — Capture exactly the requested number of bytes, preserving incomplete frames.
- [dvm_pcm_send](reference/dvm_pcm_send.md) — Submit bytes for playback, buffering a partial frame.
- [dvm_pcm_close](reference/dvm_pcm_close.md) — Retire a stream and consume its device.
- [dvm_pcm_tree_create](reference/dvm_pcm_tree_create.md) — Create immutable device publication for a delegated mount.
- [dvm_pcm_tree_serve](reference/dvm_pcm_tree_serve.md) — Serve ordinary audio files over a delegated connection.
- [dvm_pcm_tree_destroy](reference/dvm_pcm_tree_destroy.md) — Free an immutable publication after server teardown.
- [disvm-pcm-device](reference/device.md)

- [dvm_pcm_tree_create_queued](reference/dvm_pcm_tree_create_queued.md) — Publish the optional controllable queue.

## Camera

- [dvm_camera_tree_create](reference/dvm_camera_tree_create.md)
- [dvm_camera_tree_serve](reference/dvm_camera_tree_serve.md)
- [dvm_camera_tree_destroy](reference/dvm_camera_tree_destroy.md)

- [DVI1 input through VFS](INPUT.md) · [dvm_input_tree_create](reference/dvm_input_tree_create.md) · [dvm_input_tree_serve](reference/dvm_input_tree_serve.md) · [dvm_input_tree_destroy](reference/dvm_input_tree_destroy.md)

- [Linux evdev](EVDEV.md) · [dvm_evdev_config_valid](reference/dvm_evdev_config_valid.md) · [disvm-input-device](reference/disvm-input-device.md)

## Focused SDL2 input

- [SDL2 tutorial](SDL_INPUT.md)
- [dvm_sdl_input_feed_transformed](reference/dvm_sdl_input_feed_transformed.md)
- [dvm_sdl_input_bind](reference/dvm_sdl_input_bind.md)
- [dvm_sdl_input_create_unbound](reference/dvm_sdl_input_create_unbound.md)
- [dvm_sdl_input_create](reference/dvm_sdl_input_create.md) — Allocate one focused input source.
- [dvm_sdl_input_tree_create](reference/dvm_sdl_input_tree_create.md) — Publish the existing DVI1 files.
- [dvm_sdl_input_feed](reference/dvm_sdl_input_feed.md) — Normalize one borrowed host event.
- [dvm_sdl_input_admitted](reference/dvm_sdl_input_admitted.md) — Observe live data admission.
- [dvm_sdl_input_retire](reference/dvm_sdl_input_retire.md) — Withdraw publication permanently.
- [dvm_sdl_input_destroy](reference/dvm_sdl_input_destroy.md) — Free an owned source.
