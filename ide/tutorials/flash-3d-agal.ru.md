# 3D во Flash 6. Один пиксель с помощью AGAL

![Координаты попадают в op, красный цвет в oc](images/flash-3d-agal.svg)

Объект Program3D объединяет две короткие программы. Вершинная инструкция `mov op,va0` копирует четыре числа из [буфера](flash-3d-buffers.ru.md) в выходную позицию. После отсечения и растеризации `mov oc,fc0` копирует постоянный цвет RGBA в каждый покрытый отсчёт.

## 1. Соберите две инструкции

Скопируйте целиком закрытый метод `agal(id:int)` из [Stage3DDrawMovie.as](../../flashVM/examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) в класс из урока 4. Импортируйте flash.utils.ByteArray и flash.utils.Endian. Метод записывает заголовок AGAL1 с порядком байтов от младшего к старшему и одну команду MOV. Аргумент 0 выбирает вершинную стадию, 1 выбирает фрагментную. Каждый результат занимает 7 + 24 байта. [Program3D.upload](../../flashVM/doc/AVM2_PROGRAM3D_UPLOAD.ru.md) принимает два двоичных массива. Текст команд выше поясняет их содержимое.

## 2. Нарисуйте и покажите кадр

Добавьте этот код в конец ready после загрузки ib. Оставьте разрешение 2 × 2. Последний аргумент drawTriangles задаёт число треугольников.

```as3
var program:Program3D = ctx.createProgram();
program.upload(agal(0), agal(1));
ctx.setProgram(program);
var c:Vector.<Number> = new Vector.<Number>();
c.push(1, 0, 0, 1);
ctx.setProgramConstantsFromVector(Context3DProgramType.FRAGMENT, 0, c, 1);
ctx.clear(0, 0, 1, 1);
ctx.drawTriangles(ib, 0, 1);
ctx.present();
```

Пиксель (0, 0) должен стать красным. Остальные три останутся синими, включая две точки выборки на диагонали. Измените четыре компонента на (1, 1, 0, 1) и предскажите, какой пиксель станет жёлтым. Если всё осталось синим, проверьте va0, количество треугольников и порядок очистки и рисования.

## 3. Проверьте на SWF

Запустите исходный [парный тест](../../flashVM/examples/actionscript/swf13_stage3d_draw/README.ru.md) в каталоге сборки, настроенном в уроке 4. Убедитесь, что тест прошёл. При отсутствии ASC он пропускается.

```sh
cmake --build . --target flashvm_tests_avm2_stage3d_draw
ctest -V -R '^flashvm_tests_avm2_stage3d_draw$'
```

Хост проверяет видимое изображение, включая второе событие, после которого пиксель (0, 0) станет голубым. Отдельная реализация на C есть в [graphics_draw](../../flashVM/examples/embedding/graphics_draw/README.ru.md). В её первой константе зелёный канал равен четверти, поэтому первый пиксель там имеет цвет (255, 64, 0, 255).

[Назад](flash-3d-buffers.ru.md) · [Дальше](flash-3d-depth.ru.md) · [Справочник](flash-3d-api-pipeline.ru.md) · [English](flash-3d-agal.md)
