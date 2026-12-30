# API 3D. Точки и Graphics.drawTriangles

![Преобразованная точка становится парой координат вершины сетки](images/flash-3d-api-camera.svg)

**Доступность.** AS3, SWF 10. Пакеты flash.geom и flash.display. Синхронно в потоке владельца VM. Для геометрических вычислений контекст Stage3D не требуется.

Для одноцветных граней с попиксельным тестом глубины см. [BitmapData.drawMesh3D](../../flashVM/doc/AVM2_BITMAPDATA_DRAW_MESH_3D.ru.md) · [fvm_stage3d_mesh_renderer_info](../../flashVM/doc/FVM_STAGE3D_MESH_RENDERER_INFO.ru.md).

## Matrix3D и Utils3D

```as3
Matrix3D.transformVector(v:Vector3D):Vector3D
PerspectiveProjection.toMatrix3D():Matrix3D
Utils3D.projectVector(m:Matrix3D, v:Vector3D):Vector3D
```

Методы transformVector и toMatrix3D вызываются у экземпляров, projectVector вызывается у класса. Передайте матрицу проекции m и точку v той же VM. Для положения используются xyz, входное поле w игнорируется. Новый Vector3D содержит спроецированные xyz, а в поле w сохраняет преобразованную W до деления. Входные объекты остаются прежними. Новыми объектами управляет VM.

Обратная величина и произведения округляются до binary32. Нулевая W может привести к бесконечности или NaN. Отсекайте геометрию перед делением. Для projectVector значение null вызывает TypeError #2007, несовместимый тип вызывает #1034, неверное число аргументов вызывает ArgumentError #1063. См. [описание метода](../../flashVM/doc/AVM2_UTILS3D_PROJECTVECTOR.ru.md), [реализацию](../../flashVM/src/avm2/utils3d.cpp) и [композицию матриц](../../flashVM/doc/AVM2_MATRIX3D_APPENDTRANSLATION.ru.md).

## Graphics.drawTriangles

```as3
drawTriangles(vertices:Vector.<Number>, indices:Vector.<int> = null,
              uvtData:Vector.<Number> = null, culling:String = "none"):void
```

Передайте пары локальных координат XY в пикселях. Каждая тройка индексов выбирает треугольник. При indices = null используются последовательные тройки вершин. Пустой вектор индексов ничего не рисует. Для растровой заливки задайте по две нормированные координаты UV или по три значения UVT с весом интерполяции. Режим positive удаляет грани с обходом по часовой стрелке, negative удаляет грани с обратным обходом. Направление определяется до преобразования объекта при оси Y вниз.

Метод добавляет геометрию с текущей заливкой и копирует числа. Растровое изображение остаётся доступным до рисования. Значение null вместо вершин вызывает #2007, неверный тип вектора вызывает #1034, ошибка геометрии или отсечения вызывает #2004. Вырожденные треугольники пропускаются. При отказе прежний рисунок сохраняется. См. [подробности](../../flashVM/doc/AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) и [реализацию вызова](../../flashVM/src/avm2/graphics.cpp).

## Пример

Внутри MovieClip с импортом flash.geom спроецируйте один угол. Два других задайте в тех же локальных координатах. Получится прямоугольный треугольник с катетами по 40 пикселей.

```as3
var camera:PerspectiveProjection = new PerspectiveProjection();
camera.focalLength = 100;
var p:Vector3D = Utils3D.projectVector(camera.toMatrix3D(), new Vector3D(2, 0, 5));
graphics.beginFill(0x337799);
graphics.drawTriangles(Vector.<Number>([0, 0, p.x, p.y, 0, 40]));
graphics.endFill();
```

Для практики откройте уроки [о камере](flash-3d-project.ru.md), [о проверке попадания](flash-3d-mesh.ru.md) и [об индексах в Stage3D](flash-3d-buffers.ru.md).

[Дальше](flash-3d-api-pipeline.ru.md) · [К урокам](flash-3d-start.ru.md) · [English](flash-3d-api-camera.md)
