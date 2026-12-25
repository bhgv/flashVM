# fvm_scene3d_relative

[English](FVM_SCENE3D_RELATIVE.md) · [Руководство](SCENE3D_MATH.ru.md) · [Исполняемый урок](../examples/embedding/scene3d_pick/README.ru.md)

## Вычисление относительного пространственного преобразования

Переводит координаты из локальной системы source в локальную систему target, если обе матрицы относятся к одной мировой системе. Результат равен inverse(target) * source. Это преобразование, а не проекция точки сцены.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_relative(const FVM_Scene3DMatrix *source, const FVM_Scene3DMatrix *target,
                                        FVM_Scene3DMatrix *out);
```

[Объявление](../include/flashvm/scene3d.h#L60) · [Реализация](../src/capi/scene3d.cpp#L94)

Компонент: библиотека FlashVM (C ABI C89, реализация C++98). Доступна с 0.2507, включая minimal.defs. Контекст VM и графический бэкенд не нужны. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `source` | Конечная инициализированная [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) источника в мировую систему. |
| `target` | Конечная инициализированная [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) цели в ту же мировую систему. Должна быть обратима. |
| `out` | Доступная для записи [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21). Может совпадать с любым входом. |

## Результат и ошибки

Успех — [`FVM_OK`](../include/flashvm/flashvm.h#L44). Возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при нулевых указателях, нечисловых или бесконечных коэффициентах, невозможности обратить target или неконечном результате. Вырождение только source не является ошибкой. Для плохо обусловленных матриц действуют ограничения числовой точности. При отказе выходы целиком неизменны. Перед чтением результата проверьте код возврата.

## Владение, потоки и время жизни

Входы заимствуются до возврата функции, выходы принадлежат вызывающему. Выделения памяти, GC, callback, ожидания событий и удержания указателей нет. Вызовы с независимыми данными допустимы из нескольких потоков; изменение общей памяти синхронизирует вызывающий. Функция не реализует отмену.

## Пример и ограничения

В уроке относительная матрица мира по отношению к родителю восстанавливает исходное локальное преобразование с точностью binary32.

См. [полный C89-урок](../examples/embedding/scene3d_pick/README.ru.md) с командами сборки и проверяемым выводом. Это числовой ABI; связь с DisplayObject, реальный вывод и диспетчеризация ввода пока отсутствуют.

## См. также

[from_affine](FVM_SCENE3D_FROM_AFFINE.ru.md) · [compose](FVM_SCENE3D_COMPOSE.ru.md) · [project](FVM_SCENE3D_PROJECT.ru.md) · [unproject](FVM_SCENE3D_UNPROJECT.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:60](../include/flashvm/scene3d.h#L60) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
