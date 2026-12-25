# fvm_scene3d_from_affine

[English](FVM_SCENE3D_FROM_AFFINE.md) · [Руководство](SCENE3D_MATH.ru.md) · [Исполняемый урок](../examples/embedding/scene3d_pick/README.ru.md)

## Включение двумерного преобразования

Используйте преобразование, если в пространственной иерархии есть обычная матрица 2D. В XY сохраняются перенос, масштаб, поворот, отражение и скос, Z не изменяется. Результат — однородная аффинная матрица без перспективного преобразования.

## Синтаксис

```c
#include <flashvm/scene3d.h>

FVM_Result fvm_scene3d_from_affine(const FVM_Affine *affine, FVM_Scene3DMatrix *out);
```

[Объявление](../include/flashvm/scene3d.h#L43) · [Реализация](../src/capi/scene3d.cpp#L70)

Компонент: библиотека FlashVM (C ABI C89, реализация C++98). Доступна с 0.2507, включая minimal.defs. Контекст VM и графический бэкенд не нужны. Все параметры обязательны.

## Параметры

| Параметр | Контракт |
|---|---|
| `affine` | Указатель на инициализированную конечную [`FVM_Affine`](../include/flashvm/path.h#L39) (xx, yx, xy, yy безразмерны; x0 и y0 — смещения в пикселях). Не NULL. |
| `out` | Доступная для записи [`FVM_Scene3DMatrix`](../include/flashvm/scene3d.h#L21), отдельно от входной affine. При успехе заменяются все 16 коэффициентов. |

## Результат и ошибки

Успех — [`FVM_OK`](../include/flashvm/flashvm.h#L44). Возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) при нулевом указателе или коэффициенте, не представимом конечным числом binary32. Вырожденная аффинная матрица допустима. При отказе выходы целиком неизменны. Перед чтением результата проверьте код возврата.

## Владение, потоки и время жизни

Входы заимствуются до возврата функции, выходы принадлежат вызывающему. Выделения памяти, GC, callback, ожидания событий и удержания указателей нет. Вызовы с независимыми данными допустимы из нескольких потоков; изменение общей памяти синхронизирует вызывающий. Функция не реализует отмену.

## Пример и ограничения

В уроке родительская affine задаёт перенос (10,20). После преобразования в values[14] можно отдельно задать перенос по Z.

См. [полный C89-урок](../examples/embedding/scene3d_pick/README.ru.md) с командами сборки и проверяемым выводом. Это числовой ABI; связь с DisplayObject, реальный вывод и диспетчеризация ввода пока отсутствуют.

## См. также

[compose](FVM_SCENE3D_COMPOSE.ru.md) · [relative](FVM_SCENE3D_RELATIVE.ru.md) · [project](FVM_SCENE3D_PROJECT.ru.md) · [unproject](FVM_SCENE3D_UNPROJECT.ru.md)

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
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:43](../include/flashvm/scene3d.h#L43) |
| `FVM_Scene3DMatrix` | struct | [include/flashvm/scene3d.h:21](../include/flashvm/scene3d.h#L21) |
<!-- source-links:end -->
