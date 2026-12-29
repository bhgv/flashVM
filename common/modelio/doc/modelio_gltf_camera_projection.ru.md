# modelio_gltf_camera_projection

[English](modelio_gltf_camera_projection.md) · [Заголовок](../include/modelio/gltf.h#L142) · [Реализация](../src/gltf_camera.c#L110) · [Чтение камеры](modelio_gltf_decode_camera.ru.md)

```c
modelio_glb_status modelio_gltf_camera_projection(const modelio_gltf_camera *camera,
    float viewport_aspect, float out[16]);
```

Построить правостороннюю матрицу проекции 4×4 по столбцам, взгляд вдоль −Z, глубина NDC −1 на ближней плоскости, +1 на дальней (предел на бесконечности, если отсутствует). Это матрицы в соглашении OpenGL из [glTF 2.0](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#projection-matrices), не загрузка GPU. Отношение сторон viewport используется только для перспективы без явно заданного отношения. Для построения перспективы дополнительно требуется угол меньше π; декодер допускает более широкий диапазон метаданных спецификации. Отрицательный полуразмер ортопроекции сохраняется. Промежуточные расчёты double; переполнение или округление ненулевого коэффициента float в ноль запрещены.

OK записывает 16 float. ARGUMENT — неверная камера, выход или используемое отношение сторон/угол; LIMIT — непредставимый результат; при отказе выходные элементы неизменны. Нет выделений, I/O, обращения мировой матрицы камеры и преобразования глубины для backend. За последующие шаги отвечает вызывающий.

[Пример](../examples/gltf_camera/README.ru.md) · [Регрессия](../tests/gltf_camera_test.c).
