# Пространственные матрицы и выбор плоскости в C API

[English](SCENE3D_MATH.md) · [Исполняемый урок C89](../examples/embedding/scene3d_pick/README.ru.md)

## Система координат

Публичный [scene3d.h](../include/flashvm/scene3d.h) предоставляет пять числовых операций с памятью вызывающего без контекста VM, выделения памяти, GC, callback и устройства. Три новые функции с контекстом описаны отдельно в [руководстве по живым клипам](SCENE3D_CLIP.ru.md). Числовой слой общий с математикой Matrix3D AVM2. В [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) четыре последовательных столбца коэффициентов binary32. Перенос XYZ находится в индексах 12, 13, 14, четвёртая строка задаёт однородную глубину. Прежняя [`FVM_Affine`](../include/flashvm/path.h#L39) преобразуется в пространственную матрицу с неизменной z.

[`FVM_Scene3DCamera`](../include/flashvm/scene3d.h#L29) хранит центр проекции x/y и строго положительное фокусное расстояние в пикселях. Геометрию сцены задаёт вызывающий. Глаз расположен в (cx,cy,-focal). После преобразования в однородные координаты (X,Y,Z,W) выполняется проекция:

```text
stageX = (X + cx * Z/focal) / (W + Z/focal)
stageY = (Y + cy * Z/focal) / (W + Z/focal)
```

Обратное преобразование сопоставляет луч из глаза через пиксель сцены локальной плоскости z=0. Решаются два уравнения плоскости. Даже при нулевом масштабе Z сама плоскость может быть обратимой. Плоскость через глаз и пересечение в глазу или за ним отклоняются. Числовая модель проверена с вложенными преобразованиями, наклонными плоскостями и вырождением; полное отображение Player ещё не принято.

## Контракты API

Пять числовых функций ниже возвращают [`FVM_OK`](../include/flashvm/flashvm.h#L44) при успехе и [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверных указателях, числах, соответствующем вырождении/скрытии или переполнении представления. При ошибке целиком сохраняется выход вызывающего. Функции заимствуют входы только на время вызова, не удерживают указатели и допускают повторный вход с независимыми данными. Одновременное изменение входов и совпадение указателей выходных координат недопустимы.

| Функция | Входы, выходы, ограничения |
|---|---|
| [`fvm_scene3d_from_affine`](../include/flashvm/scene3d.h#L43) ([справка](FVM_SCENE3D_FROM_AFFINE.ru.md)) | Чтение конечной affine, округление пространственных коэффициентов до binary32 в out; переполнение отклоняется. |
| [`fvm_scene3d_compose`](../include/flashvm/scene3d.h#L50) ([справка](FVM_SCENE3D_COMPOSE.ru.md)) | Чтение parent и local, произведение parent * local. Входы и выход могут совпадать. |
| [`fvm_scene3d_relative`](../include/flashvm/scene3d.h#L60) ([справка](FVM_SCENE3D_RELATIVE.ru.md)) | Для source-to-world и target-to-world вычислить inverse(target) * source. Оба входа и выход могут совпадать, вырождение target даёт ошибку. |
| [`fvm_scene3d_project`](../include/flashvm/scene3d.h#L72) ([справка](FVM_SCENE3D_PROJECT.ru.md)) | Чтение world, camera и локальных x/y/z, запись разных x/y сцены в пикселях. Отсечение по краям сцены отсутствует. Точка в глазу/за ним недопустима. Выходы могут совпадать с полями камеры. |
| [`fvm_scene3d_unproject`](../include/flashvm/scene3d.h#L84) ([справка](FVM_SCENE3D_UNPROJECT.ru.md)) | Чтение world, camera и x/y сцены, запись разных локальных x/y на z=0. Вырождение или скрытое пересечение отклоняется. Выходы могут совпадать с полями камеры. |

[Реализация](../src/capi/scene3d.cpp) · [Общая математика](../src/avm2/scene3d_math.cpp) · [Тест ABI C](../tests/scene3d_api.c) · [Числовой тест](../tests/avm2_scene3d_math.cpp).

## Ограничения

Отдельный слой поз живых клипов хранит числовые копии, но этот числовой слой не подключает камеру к DisplayObject или Stage, не меняет границы объектов, не обрабатывает реальные события указателя, не отсекает полигоны у плоскости глаза, не рисует спроецированные объекты и не реализует Stage3D. 2D-деревья сохраняют прежний аффинный путь. Будущая интеграция должна использовать одну камеру и преобразование при выводе и выборе.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:50](../include/flashvm/scene3d.h#L50) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:43](../include/flashvm/scene3d.h#L43) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:72](../include/flashvm/scene3d.h#L72) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:60](../include/flashvm/scene3d.h#L60) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:84](../include/flashvm/scene3d.h#L84) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
