# modelio_gltf_decode_texture

[English](modelio_gltf_decode_texture.md) · [glTF](GLTF.ru.md) · [API](../include/modelio/gltf.h#L224) · [Code](../src/gltf_texture.c#L25)

```c
#include <modelio/gltf.h>
modelio_glb_status modelio_gltf_decode_texture(const void *data, size_t size,
    size_t texture_index, size_t max_bytes, modelio_gltf_texture *out);
```

Выбирает одну статическую 2D-текстуру по индексу с нуля из доверенного
GLB 2.0 в памяти. Например, используйте индекс из [материала](modelio_gltf_decode_material.ru.md)
и соответствующий UV-набор. Функция возвращает обычную структуру владельца;
нет заимствованных указателей и удерживаемой памяти парсера. Сам GLB может
быть освобождён сразу после вызова.

| Поле | По умолчанию | Значение |
| --- | --- | --- |
| image_index | NO_INDEX | Индекс изображения (source) |
| sampler_index | NO_INDEX | Индекс sampler |
| mag_filter | AUTO (0) | 9728 NEAREST или 9729 LINEAR |
| min_filter | AUTO (0) | 9728/9729 или 9984–9987 (все четыре варианта mipmap) |
| wrap_s, wrap_t | REPEAT (10497) | REPEAT, CLAMP_TO_EDGE (33071), MIRRORED_REPEAT (33648) |

NO_INDEX обозначает отсутствующую ссылку, а не неявный выбор текстуры.
AUTO сохраняет отсутствие явно заданного фильтра; выбор фильтра остаётся
за рендерером. При отсутствии source возможен placeholder на стороне
приложения; библиотека его не создаёт. См. [glTF 2.0, §3.8.2 и §5.26](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html).

Для всех sampler проверяются реальные объекты (не extras), уникальность
полей, целые лексемы и допустимые enum. Индексы source/sampler проверяются
как целые и корректируются библиотекой cgltf с проверкой диапазона, как
при [чтении материалов](modelio_gltf_decode_material.ru.md). Старый API
материалов сохраняет прежний договор. Стандартные общие ограничения
парсера по расширениям, sparse accessors и morph targets сохранены.
Ошибки синтаксиса, индекса, превышение max_bytes и неподдержанные
профили не меняют out. max_bytes — пик памяти парсера с учётными
заголовками, без входного буфера и структуры вызывающего; нового
фиксированного лимита количества текстур или sampler нет.

Нет загрузки URI, проверки/декодирования PNG/JPEG, извлечения BIN-данных
изображения, применения UV transform, GPU/рендеринга. Это не полная
проверка схемы glTF и не граница песочницы для недоверенного ввода.


[Пример](../examples/gltf_texture/README.ru.md) · [Test](../tests/gltf_texture_test.c).

CMake 3.10.3, Linux x86-64: 30/30 автономных тестов и примеров; ASan/UBSan нового теста прошли (LeakSanitizer отключён). Все допустимые фильтры, повтор по умолчанию, недопустимые enum, повтор полей, ссылки, точная граница бюджета, неизменность результата и пример из JSON.

В сборке FlashVM с MODELIO=ON, STEPCODE=OFF отдельная цель и тест также прошли.
