# Справочник методов пространственной геометрии SWF 10

[English](AVM2_SWF10_GEOMETRY_REFERENCE.md) · [Общее руководство](AVM2_SWF10_GEOMETRY.ru.md)

Это справочник реализованных вызываемых методов и конструкторов, а не полный каталог Player. Свойства и константы классов описаны в руководстве. Не реализованные pointAt/pointTowards остаются открытыми.

## Matrix3D

- [append](AVM2_MATRIX3D_APPEND.ru.md)
- [appendRotation](AVM2_MATRIX3D_APPENDROTATION.ru.md)
- [appendScale](AVM2_MATRIX3D_APPENDSCALE.ru.md)
- [appendTranslation](AVM2_MATRIX3D_APPENDTRANSLATION.ru.md)
- [clone](AVM2_MATRIX3D_CLONE.ru.md)
- [constructor](AVM2_MATRIX3D_CONSTRUCTOR.ru.md)
- [decompose](AVM2_MATRIX3D_DECOMPOSE.ru.md)
- [deltaTransformVector](AVM2_MATRIX3D_DELTATRANSFORMVECTOR.ru.md)
- [identity](AVM2_MATRIX3D_IDENTITY.ru.md)
- [interpolate](AVM2_MATRIX3D_INTERPOLATE.ru.md)
- [interpolateTo](AVM2_MATRIX3D_INTERPOLATETO.ru.md)
- [invert](AVM2_MATRIX3D_INVERT.ru.md)
- [prepend](AVM2_MATRIX3D_PREPEND.ru.md)
- [prependRotation](AVM2_MATRIX3D_PREPENDROTATION.ru.md)
- [prependScale](AVM2_MATRIX3D_PREPENDSCALE.ru.md)
- [prependTranslation](AVM2_MATRIX3D_PREPENDTRANSLATION.ru.md)
- [recompose](AVM2_MATRIX3D_RECOMPOSE.ru.md)
- [transformVector](AVM2_MATRIX3D_TRANSFORMVECTOR.ru.md)
- [transformVectors](AVM2_MATRIX3D_TRANSFORMVECTORS.ru.md)
- [transpose](AVM2_MATRIX3D_TRANSPOSE.ru.md)

## PerspectiveProjection

- [constructor](AVM2_PERSPECTIVEPROJECTION_CONSTRUCTOR.ru.md)
- [toMatrix3D](AVM2_PERSPECTIVEPROJECTION_TOMATRIX3D.ru.md)

## Transform

- [getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.ru.md)
- [matrix](AVM2_TRANSFORM_MATRIX.ru.md)
- [matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md)

## Utils3D

- [projectVector](AVM2_UTILS3D_PROJECTVECTOR.ru.md)
- [projectVectors](AVM2_UTILS3D_PROJECTVECTORS.ru.md)

## Vector3D

- [add](AVM2_VECTOR3D_ADD.ru.md)
- [angleBetween](AVM2_VECTOR3D_ANGLEBETWEEN.ru.md)
- [clone](AVM2_VECTOR3D_CLONE.ru.md)
- [constructor](AVM2_VECTOR3D_CONSTRUCTOR.ru.md)
- [crossProduct](AVM2_VECTOR3D_CROSSPRODUCT.ru.md)
- [decrementBy](AVM2_VECTOR3D_DECREMENTBY.ru.md)
- [distance](AVM2_VECTOR3D_DISTANCE.ru.md)
- [dotProduct](AVM2_VECTOR3D_DOTPRODUCT.ru.md)
- [equals](AVM2_VECTOR3D_EQUALS.ru.md)
- [incrementBy](AVM2_VECTOR3D_INCREMENTBY.ru.md)
- [nearEquals](AVM2_VECTOR3D_NEAREQUALS.ru.md)
- [negate](AVM2_VECTOR3D_NEGATE.ru.md)
- [normalize](AVM2_VECTOR3D_NORMALIZE.ru.md)
- [project](AVM2_VECTOR3D_PROJECT.ru.md)
- [scaleBy](AVM2_VECTOR3D_SCALEBY.ru.md)
- [subtract](AVM2_VECTOR3D_SUBTRACT.ru.md)
- [toString](AVM2_VECTOR3D_TOSTRING.ru.md)

С 0.2514 см. также [привязанную перспективную камеру](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md); это настройки и поиск ближайшей камеры, не перспективный вывод.

С 0.2516 пространственные [запросы координат DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют [общий снимок мировой матрицы и камеры](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) и числовые C API проекции/обратного луча. Обычная 2D-цепочка сохраняет прежний double-путь. См. [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md) и [урок C89](../examples/embedding/scene3d_points/README.ru.md). Перспективная растеризация и пространственные границы объектов остаются открытыми.

С 0.2518 [пространственное попадание в форму](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) использует [общий C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) и подготовленную плоскость. Поддержаны заливки, обычная обводка, проверки масок и scrollRect. Точные пространственные границы, экранозависимые обводки, перспектива растра и реальный ввод остаются открытыми.

С 0.2519 [пространственные границы сцены](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md) используют [общий C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md) для getBounds(stage), getRect(stage), hitTestPoint(false) и hitTestObject. Каждый узел проецируется отдельно; геометрия с ребра допустима. Границы кривых консервативны. Произвольные target-координаты, отсечение у глаза, растр и ввод остаются открытыми.

С 0.2521 [геометрический ввод AS3](AVM2_SPATIAL_INPUT.ru.md) использует [проверку собственных контуров](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.ru.md) и [общий обратный луч указателя](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md). Пространственные маски, viewport, hitArea, MouseEvent.localX/Y, getObjectsUnderPoint и mouseX/Y используют пространственную геометрию. Старые свойства и плоские цепочки сохраняют прежний путь; 3D drag и вывод остаются открытыми.

С 0.2523 [пространственный вывод одноцветных заливок](AVM2_SPATIAL_RENDER.ru.md) подключён к прямому растру и записи кадра через [C ABI проекции в устройство](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md). Пространственные контуры масок и viewport используют тот же путь; обводки, bitmap/gradient, текст и BitmapData.draw пока остаются affine.

