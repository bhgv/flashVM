# modelio_gltf_decode_skin

[Встроенные движения GLB](modelio_gltf_decode_motion.ru.md)

[English](modelio_gltf_decode_skin.md) · [ModelIO](../README.ru.md) · [modelio_gltf_skin_free](modelio_gltf_skin_free.ru.md)

```c
#include "modelio/gltf_skin.h"
modelio_glb_status modelio_gltf_decode_skin(const void *data, size_t size,
    size_t max_bytes, modelio_gltf_skin **out);
```

Подключите библиотеку C99 modelio. Передайте полный доверенный GLB 2.0 в data размером size байт. Бюджет max_bytes ограничивает живые выделения разбора и результата с заголовками учёта, кроме входа и накладных расходов malloc. Ноль не снимает ограничение. На успехе MODELIO_GLB_OK записывает во *out новую сетку. При ошибке *out не меняется. Возможны ARGUMENT, MALFORMED, UNSUPPORTED, LIMIT либо MEMORY с префиксом MODELIO_GLB_. Вызов синхронный, без файловых операций и отмены. Для параллельных вызовов нужны отдельные выходы и стабильный вход.

Нужна одна сцена с двумя корнями. Первый по назначению содержит сетку без преобразования, второй начинает скелет с родителями перед потомками. Поддержаны локальные переносы и кватернионы, обратные матрицы MAT4 float32, один примитив TRIANGLES с POSITION, необязательными NORMAL и TEXCOORD_0, JOINTS_0 u8/u16 и WEIGHTS_0 float32. Массив индексов необязателен. Допускаются 1–64 кости с различными непустыми именами до 127 байт без escape. Сумма весов и квадрат нормы кватерниона должны отличаться от единицы не более чем на 0,0001. Такой же допуск действует для элементов произведения мировой и обратной матриц. Масштаб, произвольные матрицы узлов и морфинг не поддержаны. Ключи анимации не извлекаются.

Вершины, индексы, кости и веса принадлежат результату. Только image.data указывает в исходный GLB. Сохраняйте его до конца использования карты PNG/JPEG. При отсутствии карты указатель пуст.

```c
modelio_gltf_skin *rig = NULL;
if (modelio_gltf_decode_skin(bytes, length, budget, &rig) == MODELIO_GLB_OK) {
    printf("%lu\n", (unsigned long)rig->joint_count);
    modelio_gltf_skin_free(rig);
}
```

С примером сборки и проверкой границ знакомит [тест](../tests/gltf_skin_test.c). [C API](../include/modelio/gltf_skin.h) · [C99](../src/gltf_skin.inc)
