# Урок: запрос пространственной позы нативного дерева MovieClip

[English](README.md) · [main.c](main.c) · [Руководство по позам клипов](../../../doc/SCENE3D_CLIP.ru.md) ·
[Руководство по числовой проекции](../../../doc/SCENE3D_MATH.ru.md)

Этот урок C89 позволяет вычислять составное преобразование реального дерева
и координаты проекции без графического бэкенда. Он создаёт нативный корень
и потомка, сохраняет пространственную позу корня, запрашивает мировую матрицу
потомка, проецирует точку, удаляет позу и повторяет запрос. В отличие от
[независимого урока выбора плоскости](../scene3d_pick/README.ru.md), здесь
обходятся реальные связи родителей VM. Это урок геометрии без окна.

## Сборка и запуск

Из отдельно расположенного компонента FlashVM, с CMake и компиляторами C/C++:

```sh
cmake -S . -B build-scene3d -DFVM_DEFS_FILE="$PWD/cmake/profiles/minimal.defs" -DFVM_BUILD_EXAMPLES=ON
cmake --build build-scene3d --target flashvm_examples_embedding_scene3d_clip_main
ctest --test-dir build-scene3d -R '^flashvm_examples_embedding_scene3d_clip_main$' -V
```

## Пошаговый разбор

1. Инициализируйте runtime и контекст, установите стандартную библиотеку,
   создайте и закрепите корень. Вызовите createEmptyMovieClip с именем
   и глубиной 1.
2. Задайте аффинные переносы корня (10,20) и потомка (5,7).
   Преобразуйте матрицу корня в пространственную, задайте перенос Z=100,
   скопируйте матрицу в корень.
3. Прочитайте сохранённую копию и запросите мировую матрицу потомка.
   Её начало (15,27,100). Локальная точка (25,10,0) становится (40,37,100).
   Камера с центром (100,50), фокусом 100 даёт (70,43.5).
   До удаления позы root запросите поддерево рисования: при require_pose=1 поза корня исключена, результат NOT_FOUND. При require_pose=0 остаётся перенос потомка (5,7,0). Обратная матрица корня не нужна.
4. Удалите явную позу корня и повторите запрос. Мировая глубина равна нулю,
   локальная точка переходит в (40,37). Ожидаемый вывод:

```text
pose 1 stage 70.000 43.500
subtree 5.000 7.000 0.000
pose 0 stage 40.000 37.000
relative 5.000 7.000 0.000
fallback 50.000 20.000
live 80.000 20.000
scalar 125.000
basis -2.000 90.000 2.000
reset 10.000 20.000
```

5. Выберите пространственное преобразование с X=50 через set_transform.
   Относительный запрос даёт (5,7,0), affine корня — (50,20).

6. Заимствуйте живую Matrix3D дважды и сравните указатели. Запишите X=80 через
   общий C API и проверьте affine. Запишите Z=125 через скалярный C API,
   прочитайте его и проверьте прежний указатель на Matrix3D. Верните (10,20),
   удалив позу одной операцией. После снятия привязки чтение Z даёт 0,
   прежние заимствованные ссылки больше не используются.
7. Программа проверяет числовые результаты. Общая метка очистки снимает
   закрепление хоста, уничтожает контекст со всеми клипами и копиями,
   затем runtime. Любой отказ или неверный результат даёт ненулевой код.

## Используемый API

Все контекстные вызовы выполняются синхронно в потоке-владельце.
Графическое устройство и внешний ввод/вывод не нужны. Мировой запрос может
вызывать обычные преобразования аффинных свойств с callback; числовые выходы
принадлежат вызывающему.

| Функция / контракт | Назначение и владение |
|---|---|
| [fvm_config_init](../../../include/flashvm/flashvm.h#L70) | Инициализирует конфигурацию вызывающего. |
| [fvm_runtime_create](../../../include/flashvm/flashvm.h#L74) | Создаёт владеющий дескриптор runtime по конфигурации. |
| [fvm_context_create](../../../include/flashvm/flashvm.h#L82) | Создаёт владеющий контекст в runtime. |
| [fvm_standard_install](../../../include/flashvm/standard.h#L23) | Устанавливает стандартные нативные методы в контексте. |
| [fvm_movieclip_create](../../../include/flashvm/movieclip.h#L121) | Создаёт управляемый GC корень; вызывающий закрепляет его. |
| [fvm_gc_pin](../../../include/flashvm/gc.h#L60) | Удерживает корень, пока хост пользуется указателем. |
| [fvm_value_string](../../../include/flashvm/value.h#L58) | Заимствует статический текст имени до вызова. |
| [fvm_value_number](../../../include/flashvm/value.h#L50) | Инициализирует аргумент глубины вызывающего. |
| [fvm_object_call](../../../include/flashvm/value.h#L184) | Вызывает createEmptyMovieClip; родитель держит возвращённого потомка. Может выполнять нативный/скриптовый код. |
| [fvm_movieclip_set_matrix](../../../include/flashvm/movieclip.h#L145) | Копирует аффинное преобразование в состояние клипа. |
| [fvm_scene3d_from_affine](../../../doc/FVM_SCENE3D_FROM_AFFINE.ru.md) | Преобразует принадлежащую вызывающему affine в пространственное значение. |
| [fvm_scene3d_clip_set_pose](../../../doc/FVM_SCENE3D_CLIP_SET_POSE.ru.md) | Сохраняет управляемую числовую копию; NULL удаляет. |
| [fvm_scene3d_clip_get_pose](../../../doc/FVM_SCENE3D_CLIP_GET_POSE.ru.md) | Копирует заданную позу; NOT_FOUND означает отсутствие явной копии. |
| [fvm_scene3d_clip_world_pose](../../../doc/FVM_SCENE3D_CLIP_WORLD_POSE.ru.md) | Копирует мировую матрицу и флаг; обходит локальный граф контекста. |
| [fvm_scene3d_clip_relative_pose](../../../doc/FVM_SCENE3D_CLIP_RELATIVE_POSE.ru.md) | Копирует матрицу между клипами и флаг; возможны callback при чтении affine. |
| [fvm_scene3d_clip_subtree_projection_state](../../../doc/FVM_SCENE3D_CLIP_SUBTREE_PROJECTION_STATE.ru.md) | Копирует позу и камеру поддерева рисования без авторской позы корня. |
| [fvm_scene3d_clip_set_transform](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) | Атомарно синхронизирует XY и позу либо возвращается в 2D. |
| [fvm_scene3d_clip_get_matrix3d](../../../doc/FVM_SCENE3D_CLIP_GET_MATRIX3D.ru.md) | Заимствует живую матрицу; не выделяет копию. |
| [fvm_scene3d_matrix3d_set](../../../doc/FVM_SCENE3D_MATRIX3D_SET.ru.md) | Публикует коэффициенты и XY атомарно. |
| [fvm_scene3d_clip_set_translation](../../../doc/FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md) | Изменить Z живой матрицы, сохранив ссылку. |
| [fvm_scene3d_clip_get_translation](../../../doc/FVM_SCENE3D_CLIP_GET_TRANSLATION.ru.md) | Прочитать локальную координату в double, Z=0 без позы. |
| [fvm_movieclip_get_matrix](../../../include/flashvm/movieclip.h#L141) | Копирует текущую affine в память вызывающего. |
| [fvm_scene3d_project](../../../doc/FVM_SCENE3D_PROJECT.ru.md) | Проецирует точку в разные выходные double. |
| [fvm_gc_unpin](../../../include/flashvm/gc.h#L70) | Снимает успешное закрепление хоста. |
| [fvm_context_destroy](../../../include/flashvm/flashvm.h#L86) | Освобождает контекст и его управляемый граф. |
| [fvm_runtime_destroy](../../../include/flashvm/flashvm.h#L78) | Освобождает runtime после контекста. |

См. [жизненный цикл встраивания](../../../doc/EMBEDDING_API.ru.md),
[нативные корни GC](../../../doc/GC_NATIVE_ROOTS.ru.md) и
[глубины MovieClip](../../../doc/MOVIECLIP_DEPTHS.md). В новых отдельных
справочных страницах указаны пространственные объявления и реализации.
Независимый set_pose меняет только числовой запрос; set_transform также
синхронизирует XY прежнего вывода. Перспективная растеризация и ввод ещё не изменены.

## Скалярные масштабы и повороты (0.2513)

Сверните scaleX до нуля, поверните локальную позу на 90 градусов вокруг Y и восстановите scaleX=-2. Убедитесь, что возвращаются отдельно заданные масштаб и угол, первый столбец имеет Z=2, сохранён тот же live. Следующие четыре функции используют одну транзакцию, как и свойства AS3:

- [fvm_scene3d_clip_get_scale](../../../doc/FVM_SCENE3D_CLIP_GET_SCALE.ru.md)
- [fvm_scene3d_clip_set_scale](../../../doc/FVM_SCENE3D_CLIP_SET_SCALE.ru.md)
- [fvm_scene3d_clip_get_rotation](../../../doc/FVM_SCENE3D_CLIP_GET_ROTATION.ru.md)
- [fvm_scene3d_clip_set_rotation](../../../doc/FVM_SCENE3D_CLIP_SET_ROTATION.ru.md)
С 0.2515 отдельный [урок копирования всего Transform](../scene3d_copy/README.ru.md) показывает независимую матрицу, цвет и сохранение камеры назначения.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_config_init` | function | [include/flashvm/flashvm.h:70](../../../include/flashvm/flashvm.h#L70) |
| `fvm_context_create` | function | [include/flashvm/flashvm.h:82](../../../include/flashvm/flashvm.h#L82) |
| `fvm_context_destroy` | function | [include/flashvm/flashvm.h:86](../../../include/flashvm/flashvm.h#L86) |
| `fvm_gc_pin` | function | [include/flashvm/gc.h:60](../../../include/flashvm/gc.h#L60) |
| `fvm_gc_unpin` | function | [include/flashvm/gc.h:70](../../../include/flashvm/gc.h#L70) |
| `fvm_movieclip_create` | function | [include/flashvm/movieclip.h:121](../../../include/flashvm/movieclip.h#L121) |
| `fvm_movieclip_get_matrix` | function | [include/flashvm/movieclip.h:141](../../../include/flashvm/movieclip.h#L141) |
| `fvm_movieclip_set_matrix` | function | [include/flashvm/movieclip.h:145](../../../include/flashvm/movieclip.h#L145) |
| `fvm_object_call` | function | [include/flashvm/value.h:184](../../../include/flashvm/value.h#L184) |
| `fvm_runtime_create` | function | [include/flashvm/flashvm.h:74](../../../include/flashvm/flashvm.h#L74) |
| `fvm_runtime_destroy` | function | [include/flashvm/flashvm.h:78](../../../include/flashvm/flashvm.h#L78) |
| `fvm_scene3d_clip_get_matrix3d` | function | [include/flashvm/scene3d.h:208](../../../include/flashvm/scene3d.h#L208) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../../../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_get_rotation` | function | [include/flashvm/scene3d.h:284](../../../include/flashvm/scene3d.h#L284) |
| `fvm_scene3d_clip_get_scale` | function | [include/flashvm/scene3d.h:266](../../../include/flashvm/scene3d.h#L266) |
| `fvm_scene3d_clip_get_translation` | function | [include/flashvm/scene3d.h:242](../../../include/flashvm/scene3d.h#L242) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../../../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../../../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_rotation` | function | [include/flashvm/scene3d.h:295](../../../include/flashvm/scene3d.h#L295) |
| `fvm_scene3d_clip_set_scale` | function | [include/flashvm/scene3d.h:276](../../../include/flashvm/scene3d.h#L276) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../../../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_set_translation` | function | [include/flashvm/scene3d.h:258](../../../include/flashvm/scene3d.h#L258) |
| `fvm_scene3d_clip_subtree_projection_state` | function | [include/flashvm/scene3d.h:640](../../../include/flashvm/scene3d.h#L640) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../../../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../../../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_matrix3d_set` | function | [include/flashvm/scene3d.h:221](../../../include/flashvm/scene3d.h#L221) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../../../include/flashvm/scene3d.h#L99) |
| `fvm_standard_install` | function | [include/flashvm/standard.h:23](../../../include/flashvm/standard.h#L23) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../../../include/flashvm/value.h#L50) |
| `fvm_value_string` | function | [include/flashvm/value.h:58](../../../include/flashvm/value.h#L58) |
<!-- source-links:end -->
