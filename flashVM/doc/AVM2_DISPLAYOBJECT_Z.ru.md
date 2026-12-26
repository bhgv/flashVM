# DisplayObject.z, x и y в пространственных преобразованиях

[English](AVM2_DISPLAYOBJECT_Z.md) · [Руководство по дереву](SCENE3D_CLIP.ru.md) · [Исполняемый урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md)

## Синтаксис и версии

```actionscript
public function get z():Number
public function set z(value:Number):void
```

Профиль SWF 10, FlashVM 0.2512. Прежние свойства x и y доступны в ранних профилях; z — новое фиксированное неперечисляемое свойство только с SWF 10. Видимость определяется версией вызывающего SWF, а не версией клипа-владельца.

## Единицы, идентичность и побочные эффекты

Координаты — локальные пиксели в системе родителя до перспективной проекции. Чтение z у плоского клипа возвращает ноль без создания матрицы. Запись z, в том числе нуля, переводит текущую локальную affine в Matrix3D, сохраняя линейные коэффициенты и перенос. При пространственной позе запись x, y или z изменяет только выбранную компоненту переноса (индексы rawData 12, 13, 14); живая Matrix3D остаётся тем же объектом. Изменения её position или rawData видны в скалярных свойствах. Пространственные коэффициенты имеют точность binary32; для двухмерных x и y сохраняется прежний путь affine. Запись обычной affine в transform.matrix либо null в matrix3D удаляет локальную пространственную позу.

Текущая политика FlashVM отклоняет NaN, бесконечность и непредставимые числа binary32 при пространственной записи с ArgumentError #2004, сохраняя прежнюю позу. Это явное ограничение реализации, а не заявление о совпадении всех граничных случаев с Flash Player. Преобразование в Number выполняется до записи; если callback valueOf заменил матрицу, используется актуальная привязка. Stage.z доступно для чтения; запись вызывает IllegalOperationError #2071.

## Пример

```actionscript
clip.x = 10;
clip.y = 20;
clip.z = 0;
var pose:Matrix3D = clip.transform.matrix3D;
clip.z = 125;
trace(clip.transform.matrix3D === pose, pose.position);
```

```text
true Vector3D(10, 20, 125)
```

[Getter C](FVM_SCENE3D_CLIP_GET_TRANSLATION.ru.md) · [Setter C](FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md) · [Общий адаптер](../src/avm2/display_spatial.cpp) · [Регрессия](../tests/fixtures/avm2/swf10/SpatialTranslationMovie.as)

Урок проверяет числовые преобразования, а не перспективную растеризацию. [Повороты и масштабы](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) реализованы отдельно; камера и проверка попадания остаются открытыми.

С 0.2514 см. также [привязанную перспективную камеру](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md); это настройки и поиск ближайшей камеры, не перспективный вывод.
