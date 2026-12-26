# Пространственные матрицы и выбор плоскости в C API

[English](SCENE3D_MATH.md) · [Исполняемый урок C89](../examples/embedding/scene3d_pick/README.ru.md)

## Система координат

Публичный [scene3d.h](../include/flashvm/scene3d.h) предоставляет числовые операции с памятью вызывающего без контекста VM, выделения памяти, GC, callback и устройства. Функции с контекстом описаны отдельно в [руководстве по живым клипам](SCENE3D_CLIP.ru.md). Числовой слой общий с математикой Matrix3D AVM2. В [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) четыре последовательных столбца коэффициентов binary32. Перенос XYZ находится в индексах 12, 13, 14, четвёртая строка задаёт однородную глубину. Прежняя [`FVM_Affine`](../include/flashvm/path.h#L39) преобразуется в пространственную матрицу с неизменной z.

[`FVM_Scene3DCamera`](../include/flashvm/scene3d.h#L29) хранит центр проекции x/y и строго положительное фокусное расстояние в пикселях. Геометрию сцены задаёт вызывающий. Глаз расположен в (cx,cy,-focal). После преобразования в однородные координаты (X,Y,Z,W) выполняется проекция:

```text
stageX = (X + cx * Z/focal) / (W + Z/focal)
stageY = (Y + cy * Z/focal) / (W + Z/focal)
```

Обратное преобразование сопоставляет луч из глаза через пиксель сцены локальной плоскости z=0. Решаются два уравнения плоскости. Даже при нулевом масштабе Z сама плоскость может быть обратимой. Плоскость через глаз и пересечение в глазу или за ним отклоняются. Числовая модель проверена с вложенными преобразованиями, наклонными плоскостями и вырождением; полное отображение Player ещё не принято.

## Контракты API

Пять исходных числовых функций ниже возвращают [`FVM_OK`](../include/flashvm/flashvm.h#L44) при успехе и [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при неверных указателях, числах, соответствующем вырождении/скрытии или переполнении представления. При ошибке целиком сохраняется выход вызывающего. Функции заимствуют входы только на время вызова, не удерживают указатели и допускают повторный вход с независимыми данными. Одновременное изменение входов и совпадение указателей выходных координат недопустимы.

| Функция | Входы, выходы, ограничения |
|---|---|
| [`fvm_scene3d_from_affine`](../include/flashvm/scene3d.h#L70) ([справка](FVM_SCENE3D_FROM_AFFINE.ru.md)) | Чтение конечной affine, округление пространственных коэффициентов до binary32 в out; переполнение отклоняется. |
| [`fvm_scene3d_compose`](../include/flashvm/scene3d.h#L77) ([справка](FVM_SCENE3D_COMPOSE.ru.md)) | Чтение parent и local, произведение parent * local. Входы и выход могут совпадать. |
| [`fvm_scene3d_relative`](../include/flashvm/scene3d.h#L87) ([справка](FVM_SCENE3D_RELATIVE.ru.md)) | Для source-to-world и target-to-world вычислить inverse(target) * source. Оба входа и выход могут совпадать, вырождение target даёт ошибку. |
| [`fvm_scene3d_project`](../include/flashvm/scene3d.h#L99) ([справка](FVM_SCENE3D_PROJECT.ru.md)) | Чтение world, camera и локальных x/y/z, запись разных x/y сцены в пикселях. Отсечение по краям сцены отсутствует. Точка в глазу/за ним недопустима. Выходы могут совпадать с полями камеры. |
| [`fvm_scene3d_unproject`](../include/flashvm/scene3d.h#L111) ([справка](FVM_SCENE3D_UNPROJECT.ru.md)) | Чтение world, camera и x/y сцены, запись разных локальных x/y на z=0. Вырождение или скрытое пересечение отклоняется. Выходы могут совпадать с полями камеры. |

[Реализация](../src/capi/scene3d.cpp) · [Общая математика](../src/avm2/scene3d_math.cpp) · [Тест ABI C](../tests/scene3d_api.c) · [Числовой тест](../tests/avm2_scene3d_math.cpp).

## Подготовленная плоскость (с 0.2517)

Когда нужно многократно проецировать точки одной плоскости z=0 или определять попадания, подготовьте её четыре строки double единожды. Для каждой строки используются коэффициенты локальных x,y и константа. Отдельные строки scaled_z и W сохраняют проверку близости к глазу. Это не полная обратная матрица 4x4; сжатие оси Z допустимо.

| Функция | Назначение |
|---|---|
| [fvm_scene3d_plane_prepare](FVM_SCENE3D_PLANE_PREPARE.ru.md) | Независимая [FVM_Scene3DPlane](../include/flashvm/scene3d.h#L375) по world и camera. |
| [fvm_scene3d_plane_project](FVM_SCENE3D_PLANE_PROJECT.ru.md) | Прямое отображение локальных x,y. |
| [fvm_scene3d_plane_unproject](FVM_SCENE3D_PLANE_UNPROJECT.ru.md) | Обратный луч из пикселей сцены. |
| [fvm_scene3d_plane_bounds](FVM_SCENE3D_PLANE_BOUNDS.ru.md) | Границы целиком видимого прямоугольника. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) при всех углах за глазом; пересечение глаза или численная неопределённость — [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). |
| [fvm_scene3d_project_bounds](FVM_SCENE3D_PROJECT_BOUNDS.ru.md) | Прямые границы видимого прямоугольника, в том числе вырожденной/необратимой плоскости. |
| [fvm_scene3d_clip_rect](FVM_SCENE3D_CLIP_RECT.ru.md) | Отсечь локальный прямоугольник по положительной глубине и четырём краям сцены до деления. |
| [fvm_scene3d_project_fill_path](FVM_SCENE3D_PROJECT_FILL_PATH.ru.md) | Спроецировать и ограничить контуры заливки с адаптивным разбиением кривых. |

[Урок C89](../examples/embedding/scene3d_plane/README.ru.md) · [Числовая регрессия](../tests/avm2_scene3d_plane.cpp). Существующий API произвольной xyz-точки и его порядок вычислений сохранены. Повторно готовьте плоскость, если изменилась матрица или камера.

## Ограничения

Отдельный слой поз живых клипов хранит числовые копии, но этот числовой слой не подключает камеру к DisplayObject или Stage, не меняет границы объектов, не обрабатывает реальные события указателя, не отсекает полигоны у плоскости глаза, не рисует спроецированные объекты и не реализует Stage3D. 2D-деревья сохраняют прежний аффинный путь. Будущая интеграция должна использовать одну камеру и преобразование при выводе и выборе.


С 0.2520 [отсечение локального прямоугольника](FVM_SCENE3D_CLIP_RECT.ru.md) использует пять однородных полуплоскостей и возвращает не более девяти вершин с локальными, экранными координатами и глубиной. API не включён в растеризатор: это подготовка для вывода, а не поддержка 3D-растра.

С 0.2522 [перспективный путь заливки](FVM_SCENE3D_PROJECT_FILL_PATH.ru.md) создаёт ограниченный путь сцены по локальным кривым, сохраняя правило заливки. В 0.2522 этот API оставался числовым базовым компонентом.

С 0.2523 [пространственный вывод одноцветных заливок](AVM2_SPATIAL_RENDER.ru.md) подключён к прямому растру и записи кадра через [C ABI проекции в устройство](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md). Пространственные контуры масок и viewport используют тот же путь; обводки, bitmap/gradient, текст и BitmapData.draw пока остаются affine.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Affine` | struct | [include/flashvm/path.h:39](../include/flashvm/path.h#L39) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_scene3d_clip_rect` | function | [include/flashvm/scene3d.h:511](../include/flashvm/scene3d.h#L511) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_plane_bounds` | function | [include/flashvm/scene3d.h:427](../include/flashvm/scene3d.h#L427) |
| `fvm_scene3d_plane_prepare` | function | [include/flashvm/scene3d.h:390](../include/flashvm/scene3d.h#L390) |
| `fvm_scene3d_plane_project` | function | [include/flashvm/scene3d.h:401](../include/flashvm/scene3d.h#L401) |
| `fvm_scene3d_plane_unproject` | function | [include/flashvm/scene3d.h:411](../include/flashvm/scene3d.h#L411) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_project_bounds` | function | [include/flashvm/scene3d.h:457](../include/flashvm/scene3d.h#L457) |
| `fvm_scene3d_project_fill_path` | function | [include/flashvm/scene3d.h:565](../include/flashvm/scene3d.h#L565) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_Scene3DCamera` | struct | [include/flashvm/scene3d.h:29](../include/flashvm/scene3d.h#L29) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
| `FVM_Scene3DPlane` | struct | [include/flashvm/scene3d.h:375](../include/flashvm/scene3d.h#L375) |
<!-- source-links:end -->
