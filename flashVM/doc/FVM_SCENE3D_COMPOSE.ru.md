# fvm_scene3d_compose

[English](FVM_SCENE3D_COMPOSE.md) · [Руководство](SCENE3D_MATH.ru.md) · [Исполняемый урок](../examples/embedding/scene3d_pick/README.ru.md)

## Композиция родительского и локального преобразований

Вычисляет parent * local в однородных координатах с хранением по столбцам. Точка сначала преобразуется в локальной системе, затем родительской матрицей. Разложения и перспективного деления нет.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_compose(const FVM_Scene3DMatrix *parent, const FVM_Scene3DMatrix *local,
                                       FVM_Scene3DMatrix *out);
```

[Объявление](../include/flashvm/scene3d.h#L50) · [Реализация](../src/capi/scene3d.cpp#L81)

Компонент: библиотека FlashVM (C ABI C89, реализация C++98). Доступна с 0.2507, включая minimal.defs. Контекст VM и графический бэкенд не нужны. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `parent` | Конечная инициализированная [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) из системы родителя в мировую. |
| `local` | Конечная инициализированная [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21) из системы потомка в родительскую. |
| `out` | Доступная для записи [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21). Может совпадать с parent, local или обоими. |

## Результат и ошибки

Успех — [`FVM_OK`](../include/flashvm/flashvm.h#L44). Возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при нулевых указателях, нечисловых или бесконечных коэффициентах или переполнении произведения. Вырожденные матрицы допустимы. При отказе выходы целиком неизменны. Перед чтением результата проверьте код возврата.

## Владение, потоки и время жизни

Входы заимствуются до возврата функции, выходы принадлежат вызывающему. Выделения памяти, GC, callback, ожидания событий и удержания указателей нет. Вызовы с независимыми данными допустимы из нескольких потоков; изменение общей памяти синхронизирует вызывающий. Функция не реализует отмену.

## Пример и ограничения

В уроке матрица наклонной локальной плоскости объединяется с переносом родителя перед проекцией точки. Перестановка аргументов меняет результат.

См. [полный C89-урок](../examples/embedding/scene3d_pick/README.ru.md) с командами сборки и проверяемым выводом. Это числовой ABI; связь с DisplayObject, реальный вывод и диспетчеризация ввода пока отсутствуют.

## См. также

[from_affine](FVM_SCENE3D_FROM_AFFINE.ru.md) · [relative](FVM_SCENE3D_RELATIVE.ru.md) · [project](FVM_SCENE3D_PROJECT.ru.md) · [unproject](FVM_SCENE3D_UNPROJECT.ru.md)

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
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:50](../include/flashvm/scene3d.h#L50) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
