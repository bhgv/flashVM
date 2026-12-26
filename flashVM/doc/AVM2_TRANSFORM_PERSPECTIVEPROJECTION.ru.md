# Transform.perspectiveProjection

[English](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.md) · [Урок AS3](../examples/actionscript/swf10_attached_projection/README.ru.md) · [Урок C89](../examples/embedding/scene3d_projection/README.ru.md)

С 0.2514 свойство фиксированное, неперечисляемое, доступное начиная с SWF 10. SWF 9 его не видит. Значение — `flash.geom.PerspectiveProjection` или null.

## Синтаксис

```actionscript
var camera:PerspectiveProjection = clip.transform.perspectiveProjection;
clip.transform.perspectiveProjection = new PerspectiveProjection();
clip.transform.perspectiveProjection.fieldOfView = 90;
clip.transform.perspectiveProjection = null;
```

[Реализация чтения и записи](../src/avm2/perspective.cpp) · [Маршрутизация Transform](../src/avm2/display_transform.cpp) · [Общий C ABI](../src/capi/scene3d_projection.cpp).

## Значения и владение

| Объект | Локальная камера по умолчанию |
|---|---|
| Автономный PerspectiveProjection | Угол 55°, ширина 500, центр (250,250). |
| Stage | Независимая камера: ширина 500, угол 55°, центр (250,250). |
| Корень документа контекста | Угол 55°, центр в половине заданной ширины и высоты кадра. |
| Обычный клип | null, пока камера не назначена. |

У клипа/корня ширина берётся из заданного SWF; для noScale применяется ширина области вывода хоста, если она известна. При отсутствии канонического кадра используется 500. Это политика текущего поэтапного C ABI; точная совместимость всех режимов масштабирования/resize пока не проверена.

- Присваивание копирует три числовых параметра, а не идентичность объекта. Установка камеры не переводит матрицу в 3D.
- Два чтения существующей камеры дают **разные живые обёртки** одной цели. Запись через одну видна другой. При изменении исходной автономной камеры после присваивания клип не меняется.
- projectionCenter — новая копия Point; редактирование её x/y не заменяет центр без присваивания.
- После null старая обёртка обычного клипа сохраняет последние наблюдавшиеся числа; её запись не восстанавливает камеру. Новое присваивание тому же клипу видно старой обёртке. У Stage/корня null возвращает неявную камеру.
- toMatrix3D() возвращает отдельную матрицу, не привязанную к Transform; центр не включается в числовую матрицу.

## Ошибки

Некорректный угол (не в (0,180) или непредставимый фокус) — ArgumentError #2182; неверное фокусное расстояние — #2186. В текущем профиле конечные координаты центра обязательны; неверный центр — #2004, null — #2007, неверный тип — #1034. Неуспешная запись сохраняет камеру. Требование конечности применяется также к автономному объекту; это явно выбранная политика сохранения состояния до проверки остальных крайних случаев Flash.

## Потоки, JIT, пределы

Интерпретатор и JIT вызывают единый нативный путь; арифметика не дублируется. Обёртка удерживает клип трассируемой ссылкой GC, не pin; клип не удерживает обёртку. Только поток-владелец. C ABI поиска ближайшей камеры ещё не меняет globalToLocal, вывод, границы и попадания; этим свойством нельзя считать поддержку Stage3D завершённой.

## C ABI

- [fvm_scene3d_projection_to_camera](FVM_SCENE3D_PROJECTION_TO_CAMERA.ru.md)
- [fvm_scene3d_projection_from_focal](FVM_SCENE3D_PROJECTION_FROM_FOCAL.ru.md)
- [fvm_scene3d_clip_get_projection](FVM_SCENE3D_CLIP_GET_PROJECTION.ru.md)
- [fvm_scene3d_clip_set_projection](FVM_SCENE3D_CLIP_SET_PROJECTION.ru.md)
- [fvm_scene3d_clip_resolve_projection](FVM_SCENE3D_CLIP_RESOLVE_PROJECTION.ru.md)
С 0.2515 см. [копирование локального Transform](AVM2_DISPLAYOBJECT_TRANSFORM.ru.md): пространственная матрица и цвет копируются в цель без совместного владения, локальная камера цели сохраняется.

С 0.2516 пространственные [запросы координат DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют [общий снимок мировой матрицы и камеры](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) и числовые C API проекции/обратного луча. Обычная 2D-цепочка сохраняет прежний double-путь. См. [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md) и [урок C89](../examples/embedding/scene3d_points/README.ru.md). Перспективная растеризация, границы и hit testing пока не включены.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_scene3d_clip_get_projection` | function | [include/flashvm/scene3d.h:305](../include/flashvm/scene3d.h#L305) |
| `fvm_scene3d_clip_resolve_projection` | function | [include/flashvm/scene3d.h:327](../include/flashvm/scene3d.h#L327) |
| `fvm_scene3d_clip_set_projection` | function | [include/flashvm/scene3d.h:315](../include/flashvm/scene3d.h#L315) |
| `fvm_scene3d_projection_from_focal` | function | [include/flashvm/scene3d.h:61](../include/flashvm/scene3d.h#L61) |
| `fvm_scene3d_projection_to_camera` | function | [include/flashvm/scene3d.h:53](../include/flashvm/scene3d.h#L53) |
<!-- source-links:end -->
