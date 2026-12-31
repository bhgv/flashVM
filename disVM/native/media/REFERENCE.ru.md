# API PCM-провайдера

[English](REFERENCE.md) · [Overview / Обзор](README.ru.md)

- [dvm_pcm_valid](reference/dvm_pcm_valid.ru.md) — Проверить геометрию PCM перед открытием.
- [dvm_pcm_open](reference/dvm_pcm_open.ru.md) — Создать однонаправленный байтовый поток.
- [dvm_pcm_recv](reference/dvm_pcm_recv.ru.md) — Захватить запрошенное число байт с сохранением неполных кадров.
- [dvm_pcm_send](reference/dvm_pcm_send.ru.md) — Передать байты на воспроизведение, сохраняя неполный кадр.
- [dvm_pcm_close](reference/dvm_pcm_close.ru.md) — Закрыть поток и освободить устройство.
- [dvm_pcm_tree_create](reference/dvm_pcm_tree_create.ru.md) — Создать неизменяемую публикацию устройства для выданного маунта.
- [dvm_pcm_tree_serve](reference/dvm_pcm_tree_serve.ru.md) — Обслужить обычные аудиофайлы через выданное соединение.
- [dvm_pcm_tree_destroy](reference/dvm_pcm_tree_destroy.ru.md) — Освободить неизменяемую публикацию после закрытия сервера.
- [disvm-pcm-device](reference/device.ru.md)

- [dvm_pcm_tree_create_queued](reference/dvm_pcm_tree_create_queued.ru.md) — Опубликовать необязательную управляемую очередь.

## Камера

- [dvm_camera_tree_create](reference/dvm_camera_tree_create.ru.md)
- [dvm_camera_tree_serve](reference/dvm_camera_tree_serve.ru.md)
- [dvm_camera_tree_destroy](reference/dvm_camera_tree_destroy.ru.md)

- [Ввод DVI1 через VFS](INPUT.ru.md) · [dvm_input_tree_create](reference/dvm_input_tree_create.ru.md) · [dvm_input_tree_serve](reference/dvm_input_tree_serve.ru.md) · [dvm_input_tree_destroy](reference/dvm_input_tree_destroy.ru.md)

- [Linux evdev](EVDEV.ru.md) · [dvm_evdev_config_valid](reference/dvm_evdev_config_valid.ru.md) · [disvm-input-device](reference/disvm-input-device.ru.md)

## Ввод SDL2 с фокусом

- [Урок SDL2](SDL_INPUT.ru.md)
- [dvm_sdl_input_feed_transformed](reference/dvm_sdl_input_feed_transformed.ru.md)
- [dvm_sdl_input_bind](reference/dvm_sdl_input_bind.ru.md)
- [dvm_sdl_input_create_unbound](reference/dvm_sdl_input_create_unbound.ru.md)
- [dvm_sdl_input_create](reference/dvm_sdl_input_create.ru.md) — Создать один источник ввода.
- [dvm_sdl_input_tree_create](reference/dvm_sdl_input_tree_create.ru.md) — Опубликовать существующие файлы DVI1.
- [dvm_sdl_input_feed](reference/dvm_sdl_input_feed.ru.md) — Нормализовать одно заимствованное событие.
- [dvm_sdl_input_admitted](reference/dvm_sdl_input_admitted.ru.md) — Наблюдать допуск данных.
- [dvm_sdl_input_retire](reference/dvm_sdl_input_retire.ru.md) — Окончательно отозвать публикацию.
- [dvm_sdl_input_destroy](reference/dvm_sdl_input_destroy.ru.md) — Освободить собственный источник.
