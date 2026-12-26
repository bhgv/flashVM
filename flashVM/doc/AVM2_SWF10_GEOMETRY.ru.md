# Пространственная геометрия SWF 10

[English](AVM2_SWF10_GEOMETRY.md) · [Исполняемый урок](../examples/actionscript/swf10_geometry/README.ru.md) · [Статус совместимости](SWF13_3D_PROGRESS.ru.md) · [Справочник каждого метода](AVM2_SWF10_GEOMETRY_REFERENCE.ru.md)

Для пространственных свойств нативных клипов см. [руководство](SCENE3D_CLIP.ru.md) и [урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md).

## Исполнение и единицы

Эти нативные классы AS3 требуют SWF 10 или более поздний допущенный контейнер. SWF 10 — новый проверяемый профиль. Интерпретатор и нативный JIT процессора вызывают общие обработчики AVM2 ([native.cpp](../src/avm2/native.cpp)). Углы поворотов Matrix3D и fieldOfView заданы в градусах, Vector3D.angleBetween и компоненты ориентации — в радианах. Координаты и переносы задаются в пикселях. Vector3D хранит Number, Matrix3D — коэффициенты binary32 в четырёх последовательных столбцах, перенос в индексах 12, 13, 14.

Все экземпляры и возвращаемые объекты принадлежат контексту VM, ссылки управляются GC. Возвращаемые векторы, матрицы и точки автономных классов независимы, если метод явно не изменяет receiver. Константы осей принадлежат классу. GPU и callback хоста не нужны. Нативные вызовы выполняются в потоке владельца контекста с существующими ограничениями GC и бюджета исполнения. Живые объекты нельзя переносить между контекстами. Ошибки AS3 передаются существующим механизмом исключений.

<a id="vector3d"></a>
## Vector3D

[Привязка и сигнатуры](../src/avm2/vector3d.cpp) · [Математика](../src/avm2/vector3d_math.cpp).

| API AS3 | Назначение |
|---|---|
| new Vector3D(x=0,y=0,z=0,w=0); x,y,z,w | Создание, чтение и запись компонент Number. [Код](../src/avm2/vector3d.cpp#L244). |
| X_AXIS, Y_AXIS, Z_AXIS | Общие единичные оси, подмена константы класса запрещена. [Код](../src/avm2/vector3d.cpp#L30). |
| length; lengthSquared | Евклидова длина xyz и её квадрат, только чтение. [Код](../src/avm2/vector3d.cpp#L30). |
| clone(); toString() | Новая копия координат; представление String соответственно. [Код](../src/avm2/vector3d.cpp#L286). |
| add(v); subtract(v) | Новый вектор суммы или разности xyz. [Код](../src/avm2/vector3d.cpp#L286). |
| incrementBy(v); decrementBy(v) | Сложение или вычитание xyz на месте, w сохраняется. [Код](../src/avm2/vector3d.cpp#L286). |
| dotProduct(v); crossProduct(v) | Скалярное произведение xyz; новый вектор нормали соответственно. [Код](../src/avm2/vector3d.cpp#L286). |
| negate(); scaleBy(s) | Изменение xyz на месте, w сохраняется. [Код](../src/avm2/vector3d.cpp#L286). |
| normalize() | Возвращает прежнюю длину, нормализует ненулевой xyz на месте. [Код](../src/avm2/vector3d.cpp#L286). |
| distance(a,b); angleBetween(a,b) | Статические расстояние xyz и угол в радианах. [Код](../src/avm2/vector3d.cpp#L286). |
| equals(v,allFour=false); nearEquals(v,tolerance,allFour=false) | Точное сравнение или допуск с необязательной четвёртой координатой; см. эталоны nearEquals. [Код](../src/avm2/vector3d.cpp#L286). |
| project() | Деление xyz на w с правилами IEEE. [Код](../src/avm2/vector3d.cpp#L286). |

Число аргументов проверяется с ArgumentError #1063, несовместимый тип даёт TypeError #1034, отсутствие обязательного вектора обрабатывается проверкой null Vector3D. Запись свойств только для чтения запрещена. NaN, бесконечности и нулевые длины требуют внимания; подтверждены случаи нынешней числовой регрессии.

<a id="matrix3d"></a>
## Matrix3D

С 0.2511 Matrix3D, присвоенная [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md), является живой. Изменения проходят общую транзакцию [C API](FVM_SCENE3D_MATRIX3D_SET.ru.md) в обоих движках, а clone(), rawData и position при чтении остаются независимыми копиями.

[Привязка](../src/avm2/matrix3d.cpp) · [Matrix3DData](../src/avm2/matrix3d_math.hpp) · [Компоненты](../src/avm2/matrix3d_component_values.cpp) · [Интерполяция](../src/avm2/matrix3d_interpolate.cpp).

| API | Аргументы, результат и изменение |
|---|---|
| new Matrix3D(rawData=null) | Единичная матрица по умолчанию, необязательный `Vector.<Number>` задаёт ровно 16 коэффициентов, null или другая длина сохраняет единичную матрицу. [Код](../src/avm2/matrix3d.cpp#L190). |
| rawData | При чтении новый `Vector.<Number>` из 16 элементов; при записи копирование ровно 16 коэффициентов, null или другая длина оставляют матрицу прежней. [Код](../src/avm2/matrix3d.cpp#L96). |
| position | При чтении новый Vector3D; при записи xyz в столбец переноса, null игнорируется. [Код](../src/avm2/matrix3d.cpp#L238). |
| determinant | Определитель полной матрицы 4x4, только чтение. [Код](../src/avm2/matrix3d.cpp#L204). |
| clone(); identity() | Новая копия; сброс текущей матрицы к единичной соответственно. [Код](../src/avm2/matrix3d.cpp#L365). |
| invert(); transpose() | invert заменяет матрицу и возвращает true, при вырождении false и неизменная матрица; transpose меняет строки и столбцы. [Код](../src/avm2/matrix3d.cpp#L365). |
| append(m); prepend(m) | Изменение receiver, матрица m применяется после или до текущей. [Код](../src/avm2/matrix3d.cpp#L365). |
| appendScale(x,y,z); prependScale(x,y,z) | Масштаб в мировых или локальных координатах. [Код](../src/avm2/matrix3d.cpp#L306). |
| appendTranslation(x,y,z); prependTranslation(x,y,z) | Перенос в мировых или локальных координатах. [Код](../src/avm2/matrix3d.cpp#L306). |
| appendRotation(degrees,axis,pivot=null); prependRotation(degrees,axis,pivot=null) | Поворот вокруг axis через необязательную точку pivot в мировых или локальных координатах. [Код](../src/avm2/matrix3d.cpp#L306). |
| transformVector(v); deltaTransformVector(v) | Новый Vector3D точки или смещения; входной w игнорируется. [Код](../src/avm2/matrix3d.cpp#L365). |
| transformVectors(input,output) | Чтение троек xyz из `Vector.<Number>` и запись результата, рост короткого нефиксированного выхода. [Код](../src/avm2/matrix3d.cpp#L266). |
| decompose(style=Orientation3D.EULER_ANGLES) | Новый `Vector.<Vector3D>` с копиями переноса, поворота и масштаба. [Код](../src/avm2/matrix3d_component_values.cpp#L105). |
| recompose(parts,style=Orientation3D.EULER_ANGLES) | Чтение первых трёх типизированных компонент и восстановление; короткий вектор или null-компонента дают false без замены матрицы. [Код](../src/avm2/matrix3d_component_values.cpp#L105). |
| Matrix3D.interpolate(a,b,t); interpolateTo(b,t) | Новая или изменённая матрица; интерполяция переноса и нормализованного поворота по короткой дуге, с описанными ниже ограничениями. [Код](../src/avm2/matrix3d_interpolate.cpp#L101). |

Полные арности и проверки определены связанной реализацией. Обязательный null даёт #2007, несовместимый тип #1034, неверное число аргументов #1063. Короткий фиксированный буфер не расширяется (#1126). Неверное имя ориентации даёт #2187. Нулевой запрошенный масштаб и неединичный кватернион проверяются реализацией; нулевой масштаб при recompose может дать вырожденную матрицу. Декомпозиция отбрасывает сдвиг и перспективу, нечётное отражение относится к Z. Интерполяция не интерполирует масштаб и сдвиг, часть числовых эталонов получена из более поздней версии Player. `Matrix3D.pointAt` и прочие отсутствующие в таблице API остаются открытыми.

<a id="perspective"></a>
## PerspectiveProjection и Utils3D

[PerspectiveProjection](../src/avm2/perspective.cpp) · [Utils3D](../src/avm2/utils3d.cpp).

| API | Аргументы, результат и изменение |
|---|---|
| new PerspectiveProjection() | Автономная камера, начальный угол 55 градусов, ширина 500 пикселей, центр (250,250). [Код](../src/avm2/perspective.cpp#L230). |
| fieldOfView | Number в открытом интервале (0,180) градусов, меняет focalLength. Неверные границы #2182. [Код](../src/avm2/perspective.cpp#L272). |
| focalLength | Положительный Number в пикселях, меняет угол. Неверные границы #2186. [Код](../src/avm2/perspective.cpp#L272). |
| projectionCenter | Чтение или запись копии Point, null даёт #2007. [Код](../src/avm2/perspective.cpp#L243). |
| toMatrix3D() | Новая матрица однородной проекции с глубиной в w, центр сцены здесь не применяется. [Код](../src/avm2/perspective.cpp#L341). |
| Utils3D.projectVector(matrix,point) | Преобразование и деление xyz на однородный w, новый Vector3D с глубиной в w. [Код](../src/avm2/utils3d.cpp#L109). |
| Utils3D.projectVectors(matrix,input,screen,uvt) | Чтение троек xyz, заполнение пар xy, изменение только T в UVT на обратную глубину. Короткие нефиксированные выходы растут, лишние имеющиеся значения сохраняются. [Код](../src/avm2/utils3d.cpp#L109). |

Графический backend не требуется. Камера может быть автономной либо [привязанной к клипу или Stage](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) с 0.2514. [Перенос DisplayObject.x/y/z](AVM2_DISPLAYOBJECT_Z.ru.md) подключён в 0.2512. [Масштабы и повороты](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md) подключены с 0.2513. Спроецированные границы и попадания, GPU и `Utils3D.pointTowards` требуют дальнейшей работы. Используйте указанные типы буферов и обрабатывайте ошибки исполнения или выделения памяти. Команды воспроизводимой компиляции и четырёх вариантов исполнения приведены в уроке.

С 0.2515 см. [копирование локального Transform](AVM2_DISPLAYOBJECT_TRANSFORM.ru.md): пространственная матрица и цвет копируются в цель без совместного владения, локальная камера цели сохраняется.

С 0.2516 пространственные [запросы координат DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют [общий снимок мировой матрицы и камеры](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) и числовые C API проекции/обратного луча. Обычная 2D-цепочка сохраняет прежний double-путь. См. [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md) и [урок C89](../examples/embedding/scene3d_points/README.ru.md). Перспективная растеризация и пространственные границы объектов остаются открытыми.

С 0.2518 [пространственное попадание в форму](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) использует [общий C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md) и подготовленную плоскость. Поддержаны заливки, обычная обводка, проверки масок и scrollRect. Точные пространственные границы, экранозависимые обводки, перспектива растра и реальный ввод остаются открытыми.

С 0.2519 [пространственные границы сцены](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md) используют [общий C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md) для getBounds(stage), getRect(stage), hitTestPoint(false) и hitTestObject. Каждый узел проецируется отдельно; геометрия с ребра допустима. Границы кривых консервативны. Произвольные target-координаты, отсечение у глаза, растр и ввод остаются открытыми.

С 0.2521 [геометрический ввод AS3](AVM2_SPATIAL_INPUT.ru.md) использует [проверку собственных контуров](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.ru.md) и [общий обратный луч указателя](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md). Пространственные маски, viewport, hitArea, MouseEvent.localX/Y, getObjectsUnderPoint и mouseX/Y используют пространственную геометрию. Старые свойства и плоские цепочки сохраняют прежний путь; 3D drag и вывод остаются открытыми.

[Пути Graphics.drawPath и кубические кривые](AVM2_GRAPHICS_DRAWPATH.ru.md) используют общий сохраняемый C ABI и версионные допуски. Реальное воспроизведение SWF 13 пока закрыто.

С 0.2523 [пространственный вывод одноцветных заливок](AVM2_SPATIAL_RENDER.ru.md) подключён к прямому растру и записи кадра через [C ABI проекции в устройство](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md). Пространственные контуры масок и viewport используют тот же путь; обводки, bitmap/gradient, текст и BitmapData.draw пока остаются affine.
