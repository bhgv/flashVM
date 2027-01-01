# modelio_gltf_decode_motion

[English](modelio_gltf_decode_motion.md)

```c
#include "modelio/gltf_motion.h"
modelio_glb_status modelio_gltf_decode_motion(const void *data, size_t size,
    size_t index, size_t max_bytes, modelio_gltf_motion **out);
```

Подключите библиотеку modelio на C99. Передайте полный доверенный GLB 2.0 data из size байт. index выбирает движение с нуля. max_bytes ограничивает одновременно выделенную память парсера и результата без входных данных и внутренних расходов malloc. Нулевой бюджет запрещает выделения. Вызов синхронный, без ввода-вывода. Для одновременных вызовов нужны стабильные входы и разные указатели результата.

Требования к сцене и обратным матрицам те же, что у [скелета](modelio_gltf_decode_skin.ru.md). Декодер проверяет скелет и выбранные каналы без распаковки сетки и текстур. Для 1–64 суставов допустимы пути translation и rotation в локальных координатах с LINEAR или STEP и float32. У каждого канала своя строго возрастающая последовательность неотрицательных меток в секундах с min и max. Единственный ключ задаёт постоянный канал. Объединение меток с нулём должно дать 2–256 разных значений. До первого ключа действует его значение, после последнего сохраняется конечная поза канала.

При добавлении меток декодер интерполирует переносы линейно и повороты по короткой дуге кватернионов. На пути STEP действует предыдущий ключ. Для воспроизведения между соседними позами проверьте биты MODELIO_STEP_TRANSLATION и MODELIO_STEP_ROTATION в step[j] по отдельности. Удерживайте отмеченные компоненты сустава j на нижнем значении до достижения верхнего ключа. Остальные компоненты интерполируйте как обычно. Повороты задаются кватернионами XYZW с погрешностью квадрата нормы до 0,0001. Для пропущенных каналов берутся исходные значения суставов. Нет CUBICSPLINE, scale и морфинга.

При MODELIO_GLB_OK в *out записывается независимая копия. clip_count задаёт число движений, key_count задаёт число меток seconds. Для ключа t и кости j берите poses[t * joint_count + j]. При ошибках ARGUMENT, UNSUPPORTED, MALFORMED, LIMIT и MEMORY с префиксом MODELIO_GLB_ выход не меняется. Результат освобождайте через [modelio_gltf_motion_free](modelio_gltf_motion_free.ru.md).

```c
modelio_gltf_motion *clip = NULL;
if (modelio_gltf_decode_motion(data, size, 0, budget, &clip) == MODELIO_GLB_OK) {
    printf("%lu / %lu\n", (unsigned long)clip->joint_count, (unsigned long)clip->key_count);
    modelio_gltf_motion_free(clip);
}
```

[glTF 2.0](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#animations) · [C99](../tests/gltf_motion_test.inc)
