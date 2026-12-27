# Bundled dependency sources / Встроенные исходники зависимостей

Core libraries are compiled locally. SQLite and the libraries shared by the host and DisVM
are documented in the [root external directory](../../external/README.md).

| Directory | Pinned version | When compiled |
| --- | --- | --- |
| [minimp3](minimp3/README.md) | ea99364f, CC0-1.0 | Always, scalar Layer-III core decoder |
| mini_regex | Existing project implementation | Always |
| [pcre2](pcre2/README.md) | PCRE2 10.49, BSD-3-Clause | Always, 16-bit AS3 RegExp |
| flash_case | Ruffle 2372a4e, Flash UCS2 mappings; MIT | Loaded AVM1 casing; header only |
| [avmplus_errors](avmplus_errors/README.md) | Adobe AVMplus 65a05927, English templates, MPL-2.0 | AS3 Error diagnostics |
| zlib | 1.3.1 | Always, for bounded CWS loading |
| [LZMA decoder](lzma/README.md) | 7-Zip SDK 26.06, public domain | Always, bounded SWF13 ZWS loading |
| agg | AGG 2.4 core at the recorded fork commit | `GRAPHICS_AGG` |
| cairo | 1.16.0, image + optional PNG/SVG | `GRAPHICS_CAIRO` or `IMAGE_CODECS` |
| pixman | 0.38.4, scalar core with thread-local storage | With Cairo |
| freetype | 2.14.3 | `FONTS` (default) |
| harfbuzz | 1.8.8 + C++98 patch | `FONTS` |
| libunibreak | 6.1 | `FONTS` |
| fribidi | 1.0.16 | `FONTS` |
| [sqlite](../../external/sqlite/PROVENANCE.json) | 3.50.4 amalgamation | `SQLITE` (default) |
| [JSON-GLib](json-glib/README.md) | 1.6.6, LGPL-2.1-or-later | Linux Clutter3D SDK, GLX and GLES2 |
| libpng | 1.6.59 | `IMAGE_CODECS` (default) |
| giflib | 5.2.2 | `IMAGE_CODECS` |
| libjpeg | IJG 9f | `IMAGE_CODECS` |
| nanosvg | Pinned commit in PROVENANCE.json | `IMAGE_CODECS` |

The compatibility pins are deliberate, not a claim to ship the latest upstream
releases. Cairo 1.18.4 requests C11 in its upstream build; this checkpoint instead
validates the 1.16.0 image profile with documented C89 adaptations. SQLite keeps
its full 64-bit ABI; LP64 uses C89 `long`, other targets need a native compiler or
system 64-bit type. Actual execution is validated on Linux x86_64 only.

Each new dependency has `PROVENANCE.json` with the official archive URL and
SHA-256, upstream licensing notices, and `flashvm.patch` containing every local
source change. `SOURCES.sha256` covers the vendored upstream files. See
[build keys](../doc/BUILD_DEFINITIONS.md) and
[dependency policy](../doc/EXTERNAL_DEPENDENCIES.md).

Исходники SQLite и библиотек для плеера и DisVM находятся в [корневой external](../../external/README.md).
Библиотеки собираются из включённых исходников без сетевых загрузок и без
поиска системных установок. Растеризатор выбирается в корневом `DEFS.txt`.
По умолчанию включены AGG и SQLite; Cairo/Pixman собираются при выборе
`GRAPHICS_CAIRO` или `IMAGE_CODECS`. Версии зафиксированы ради проверяемой совместимости, а не как
утверждение об актуальности upstream. Лицензии, происхождение, контрольные суммы
и патчи сохранены. Подробнее: [ключи сборки](../doc/BUILD_DEFINITIONS.ru.md).

Image read/write integration: [English](../doc/IMAGE_CODECS.md), [Русский](../doc/IMAGE_CODECS.ru.md).

Font/vector integration: [English](../doc/FONT_LIBRARIES.md), [Русский](../doc/FONT_LIBRARIES.ru.md).
All selected bundled targets are STATIC even with BUILD_SHARED_LIBS=ON.
Все выбранные библиотеки external собираются статически.
