# Ход работ по SWF 10–24

[English](SWF13_3D_PROGRESS.md) · [Роадмап R01–R25](SWF13_3D_ROADMAP.ru.md)

## 0.2530 — R07 · Транзакционное добавление в живые векторы GraphicsPath

[Общий нативный C ABI добавления и проверки](FVM_GRAPHICS_PATH_VECTOR_APPEND.ru.md) проверяет один селектор по общим правилам полного декодера и добавляет команду с численными операндами в удерживаемые корнями точные Vector.&lt;int&gt; и Vector.&lt;Number&gt; одного контекста. Оба буфера резервируют память до логической публикации, прежние элементы и длины сохраняются при ошибке. Учитываются общий бюджет VM и нативные пределы размера; игнорируемые wide-координаты копируются, не интерпретируются. Класс AS3 ещё не допускается.

[Нативная регрессия](../tests/avm2_graphics_path_vector.cpp) проверяет неверные селекторы, типы, владельца, число операндов, версии, fixed, пределы размеров, исчерпание работы между двумя списаниями и GC; [внутренний урок C++98](../examples/embedding/graphics_path_vector/README.ru.md) показывает копирование и декодирование после GC.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_path_vector flashvm_examples_embedding_graphics_path_vector_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_path_vector|flashvm_examples_embedding_graphics_path_vector_main) — R07 · Классы селекторов Graphics и версионные определения

[Нативные классы параметров](AVM2_SWF10_GRAPHICS_OPTIONS.ru.md): GraphicsPathCommand, GraphicsPathWinding, TriangleCulling с SWF 10. Общая таблица параметров использует численные селекторы C ABI пути; константы — собственные фиксированные неперечисляемые члены. Токены поддерживают прямое и рефлективное разрешение имён, неизменяемые константы и вызов существующих мостов drawPath/drawTriangles. Общий допуск по SWF теперь обслуживает и статический ABC, и рефлективное определение классов векторов, геометрии и селекторов Graphics SWF 10.

[Ролик SWF 10](../tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as), [динамические ворота SWF 9](../tests/fixtures/avm2/graphics_options_gate/GraphicsOptionsGateMovie.as), [статические ворота SWF 9](../tests/fixtures/avm2/graphics_options_static_gate/GraphicsOptionsStaticGateMovie.as), [урок AS3](../examples/actionscript/swf10_graphics_options/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_options_admission flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as
```

Приёмка: [полный CI](https://github.com/bhgv/flashVM/actions/runs/51896134908), Linux x86-64 и ARM64, на каждой: 11 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform, 452 общих (431 пройден, 21 пропущен), 274 растра/геометрии (273 пройдено, один реальный SWF runner отдельно запущен), 19 C ABI/учебных и две headless minimal проверки. 111 успешных пар интерпретатор/JIT реальных роликов (97 timeline, 6 input, 4 spatial raster, 4 растровых Graphics path/triangles, включая повторные примеры); две пары статического допуска SWF 9 и две пары SWF 13 явно отклонены до trace. Динамический запрет рефлексии SWF 9 и ролик параметров SWF 10 проверены обоими движками и при двух настройках компилятора.

Константа класса CUBIC_CURVE_TO и допуск воспроизведения SWF 13 пока отсутствуют. Типизированные экземпляры этих классов параметров, полная историческая семантика рефлексии/конструктора, объекты GraphicsPath/GraphicsTrianglePath и IGraphicsData, мировая текстурированная геометрия и допуск смешанного Loader остаются открытыми.

## 0.2528 — R07 · Сохраняемый Graphics.drawTriangles

[AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) с SWF 10 использует одну таблицу нативных методов и [общий C ABI](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md) для обоих режимов и хоста. Типизированные вершины, индексы и UV/UVT проверяются и копируются с учётом лимита работы VM; culling выполняется в локальных координатах, пустые индексы ничего не рисуют, ошибка не публикует часть ввода. Нативная сохраняемая часть удерживает развернутый численный mesh и контур силуэта, живой bitmap, восстанавливает affine mesh устройства без повторного culling и использует общий растр для прямого вывода и записи.

[Реальный ролик SWF 10](../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as), [ворота рефлексии SWF 9](../tests/fixtures/avm2/graphics_triangles_gate/GraphicsTrianglesGateMovie.as), [пиксельный runner прямого вывода и записи](../tests/avm2_graphics_triangles_render.cpp), [урок AS3](../examples/actionscript/swf10_graphics_triangles/README.ru.md), [урок сохраняемого C89](../examples/embedding/graphics_triangles/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_triangles_render flashvm_examples_embedding_graphics_triangles_main
ctest --test-dir build-r04 -R '^flashvm_examples_embedding_graphics_triangles_main$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_triangles_render flashVM/tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as
```

Приёмка: [полный CI](https://github.com/bhgv/flashVM/actions/runs/51894987673), Linux x86-64 и ARM64, на каждой: 11 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform, 451 общих (431 пройден, 20 пропущено), 274 растра/геометрии (273 пройдено, один реальный SWF runner отдельно запущен), 19 C ABI/учебных и две headless minimal проверки. 103 успешные пары интерпретатор/JIT реальных роликов (89 timeline, включая две повторные пары урока, 6 input, 4 spatial raster, 4 GraphicsPath/Triangles raster); две пары SWF 13 явно отклонены. Реальные пиксели SWF 10 сверены в 10 независимых точках двух видов хоста, прямой/записанный RGBA совпадает после GC; обе настройки компилятора дают пять нативных входов JIT без fallback. Реальный SWF 9 исключает метод. [Короткий gate](https://github.com/bhgv/flashVM/actions/runs/51894696326) также прошёл. C89 урок выводит both 1 1, culled 0 1, preserved 1 в графической и minimal сборках.

Остаются GraphicsPath/GraphicsTrianglePath и IGraphicsData, классы констант, AA, явные UV градиента, мировая перспектива текстурных треугольников, точная семантика покрытия/перекрытия с векторным sink и масками/фильтрами, смешанный Loader и исторический эталон ошибок. Одноцветная перспектива/sink и bitmap/gradient без UV используют контур. Это Graphics display list, не Stage3D; допуск проигрывателя пока SWF 10.

## 0.2527 — R07 · Affine-копия и независимый вывод mesh

[Affine C ABI](FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md) копирует преобразованную геометрию, сохраняя UVT, индексы и исходный порядок оставшихся треугольников; локальный culling не повторяется после отражения. [C-вход независимой записи](FVM_MOVIE_RASTER_MESH.ru.md) владеет mesh и копией текстуры, учитывает их в существующем бюджете записи и использует тот же нативный растр mesh при выводе, включая целый сдвиг начала отсечённой/локальной плитки. Контуры используются только для измерения; прежние ключи кэша только контура и предпросмотр сплошных контуров отключены для mesh.

[Численный и пиксельный тест записи](../tests/avm2_graphics_mesh_record.cpp), [урок affine C89](../examples/embedding/graphics_mesh_transform/README.ru.md), [урок записи C++98](../examples/embedding/graphics_mesh_record/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_record flashvm_examples_embedding_graphics_mesh_transform_main flashvm_examples_embedding_graphics_mesh_record_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_record|flashvm_examples_embedding_graphics_mesh_(transform|record)_main)$' -V
```

Приёмка: [полный CI](https://github.com/bhgv/flashVM/actions/runs/51894173691) прошёл на Linux x86-64 и ARM64: по 11 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform, 450 общих (431 пройден, 19 пропущено), 274 растровых/геометрических (273 пройдено, один реальный SWF runner отдельно запущен), 18 C ABI/учебных проверок. Завершены 95 пар интерпретатор/JIT реальных роликов (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath); две пары SWF 13 всё ещё явно отклонены. [Отдельный графический и minimal gate](https://github.com/bhgv/flashVM/actions/runs/51893582847) также прошёл. Пример C89 сообщает площадь -16 и выборку 0.25/0.25; C++98 — красный/зелёный после освобождения источников. Нативная запись проверяет равенство прямого/повторного вывода, отражённые UV, UVT, сдвиг отсечения и ошибку приёма.

Эта серия не публикует сохраняемый AS3 mesh или drawTriangles. Нет перспективной мировой проекции mesh, AA, Stage3D, GPU, ключа кэша и точного исторического эталона ошибок. Бюджет копирования проверяется при записи; отсечённый лимит и доступность графики — при выводе. Прежняя семантика очистки/ошибок записи не изменена. Предыдущие открытые работы R06/R07 не завершены.

## 0.2526 — R07 · Эталонный растр треугольников UV/UVT

[C ABI mesh raster](FVM_GRAPHICS_MESH_DRAW.ru.md) применяет проверку по центру пикселя с правилом top-left для обоих направлений обхода и существующие texture sampler и RGBA-композитор. Необязательные нормализованные UV/UVT, повтор, продолжение края, ближайшая и билинейная фильтрация с учётом альфы, поканальные multiply/add. Предварительный ограниченный отсечённый объём работы; публикация активных байтов после полного рисования, сохраняются padding и семантика совпадения буферов.

[Пиксельный тест](../tests/avm2_graphics_mesh_draw.cpp), [урок текстуры C89](../examples/embedding/graphics_mesh_draw/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_draw flashvm_examples_embedding_graphics_mesh_draw_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_draw|flashvm_examples_embedding_graphics_mesh_draw_main)$' -V
```

Приёмка: [GitHub Actions 51892654992](https://github.com/bhgv/flashVM/actions/runs/51892654992) и [графический/minimal этапы 51892363046](https://github.com/bhgv/flashVM/actions/runs/51892363046), Linux x86-64 и ARM64. На каждой архитектуре, player-images: 10 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 449 пакетных SWF/AVM2/worker (430 прошли, 19 явно пропущены, 0 ошибок), 274 теста растра/контуров/масок/viewport (273 прошли, один runner исходных роликов пропущен CTest и выполнен отдельно), 16 проверок C ABI и уроков. 95 пар интерпретатор/JIT (83 timeline, 6 ввод, 4 пространственный растр, 2 растр GraphicsPath); две пары отказа допуска SWF 13, не воспроизведение. Аналитические тесты mesh: два разных обхода с общей диагональю, альфа перекрытия, транзакционный лимит работы, padding, квадранты affine UV, UVT, совпадение текстурных буферов, отсечение отрицательных координат, repeat, фильтрация с учётом альфы, неверный стиль/UV. Урок C89 вывел quad red green blue yellow; budget 31 preserves 16 pixels. Отдельный профиль minimal прошёл проверку валидации без графики и неизменной поверхности. Проверены относительные ссылки и номера строк 12 страниц справочника/уроков. Пропущенные тесты не считаются пройденными.

Это эталонный C ABI устройства, не сохраняемый AS3 drawTriangles и не Stage3D; без проекции world, градиента, обводки, интеграции масок и AA краёв. Без графики после валидации возвращает UNSUPPORTED. Почти вырожденное покрытие и историческое поведение ошибок не сертифицированы. Предыдущие открытые этапы R06 и R07 не закрыты.

## 0.2525 — R07 · Численный mesh треугольников и UVT

[Mesh C ABI](FVM_GRAPHICS_MESH_BUILD.ru.md) копирует ограниченные индексированные или последовательные треугольники с необязательными UV/UVT, проверяет каждый вход до публикации и сохраняет порядок оставшихся исходных треугольников. [Sample C ABI](FVM_GRAPHICS_MESH_SAMPLE.ru.md) проверяет покрытие с границей и вычисляет аффинный UV либо перспективный UVT; [Outline C ABI](FVM_GRAPHICS_MESH_OUTLINE.ru.md) возвращает контуры одинакового обхода для одноцветного nonzero объединения. Функции независимы от контекста и backend, предназначены для общего нативного моста.

[Численный тест](../tests/avm2_graphics_mesh.cpp), [урок C89](../examples/embedding/graphics_mesh/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_mesh$' -V
```

Приёмка: [GitHub Actions 51891623100](https://github.com/bhgv/flashVM/actions/runs/51891623100), Linux x86-64 и ARM64, player-images. На каждой архитектуре: 9 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 448 пакетных SWF/AVM2/worker (429 прошли, 19 явно пропущены, 0 ошибок), 274 теста растра/контуров/масок/viewport (273 прошли, один runner исходных роликов пропущен CTest и выполнен отдельно), 15 проверок C ABI и уроков. 95 пар интерпретатор/JIT (83 timeline, 6 ввод, 4 пространственный растр, 2 растр GraphicsPath); две пары отказа допуска SWF 13, не воспроизведение. Каждый пиксельный JIT-прогон GraphicsPath дал 6 нативных входов. Численный эталон mesh проверил 338 точек обоих обходов; урок C89 вывел triangles 2, second area -100, uvt 0.190476 0.571429 2.100000, union 1 1, culled 1. Проверены относительные ссылки и номера строк 10 изменённых страниц справочника/уроков. Пропущенные тесты не считаются пройденными.

Эта серия не открывает AS3 drawTriangles, GraphicsTrianglePath, IGraphicsData или растеризацию текстур. Положительный T, точные размеры, диапазоны координат и вырожденность — политика численной безопасности; историческое поведение ошибочных потоков и точные предикаты почти вырожденных фигур остаются открытыми. Перспективные обводки/bitmap/gradient/text из R06, Stage3D и предыдущие незакрытые этапы не завершены.

## 0.2524 — R07 · Типизированный GraphicsPath и winding

[Численный C ABI](FVM_GRAPHICS_PATH_BUILD.ru.md), [сохраняемый C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md), [метод AS3 и рефлексия](AVM2_GRAPHICS_DRAWPATH.ru.md). Декодирование и копирование типизированных путей через существующее сохраняемое перо, единая таблица вызова и рефлексии, сохранение курсора при некорректном входе. SWF 10 drawPath использует evenOdd либо nonZero; кубический селектор и перо SWF 13 имеют общий C ABI, но реальное воспроизведение SWF 13 пока за пределом допуска.

[Численный тест](../tests/avm2_graphics_path.cpp), [пиксельный тест](../tests/avm2_graphics_path_render.cpp), [урок AS3](../examples/actionscript/swf10_graphics_path/README.ru.md), [урок C89](../examples/embedding/graphics_path/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_path flashvm_tests_avm2_graphics_path_render
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_path$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render flashVM/tests/fixtures/avm2/graphics_path/GraphicsPathMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render --expect-unsupported --swf-version 13 \
  flashVM/tests/fixtures/avm2/graphics_path_cubic/GraphicsPathCubicMovie.as
```

Приёмка: [GitHub Actions 51890691755](https://github.com/bhgv/flashVM/actions/runs/51890691755), Linux x86-64 и ARM64, player-images. На каждой архитектуре: 8 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 447 пакетных SWF/AVM2/worker (428 прошли, 19 явно пропущены, 0 ошибок), 274 теста растра/контуров/масок/viewport (273 прошли, один runner исходных роликов пропущен CTest и выполнен отдельно), 14 проверок C ABI и уроков. 95 пар интерпретатор/JIT (83 timeline, 6 ввод, 4 пространственный растр, 2 растр GraphicsPath); два независимых варианта сборки реального SWF 13 отклонены в обоих режимах с UNSUPPORTED, не воспроизведены. Каждый пиксельный JIT-прогон GraphicsPath дал 6 нативных входов без fallback. 12 аналитических пиксельных точек для двух преобразований устройства, полное совпадение RGBA прямого и независимого растра после GC. Урок C89 проверил commands 10, evenOdd 1 0, nonZero 1 1, preserved 1, cubic 1 0 1 0. Проверены 12 страниц справочника и уроков, ссылки на исходники и исторический хвост. Пропущенные тесты не считаются пройденными.

Раздельные сохраняемые части между вызовами, класс-токены GraphicsPathCommand/GraphicsPathWinding, объекты GraphicsPath и IGraphicsData, drawGraphicsData, drawTriangles, UVT, смешанный Loader и исторический эталон ошибок остаются открытыми. Перспективные обводки/bitmap/gradient/text из R06 и Stage3D не завершены. Тест SWF 13 проверяет отказ допуска до R11; это не воспроизведение.

## 0.2523 — R06 · Реальный перспективный растр одноцветной заливки

[C ABI проекции в устройство](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md) переносит affine хоста в однородные числители до деления. [Рендеринг](AVM2_SPATIAL_RENDER.ru.md) получает world/camera один раз на узел и использует тот же числовой контур для прямого растра, detached recording, геометрической маски, scrollRect и фона. Плоские цепочки сохраняют прежний путь; preview-кэш affine не применяется к пространственной заливке.

[Пиксельный тест](../tests/avm2_scene3d_render.cpp), [SWF10 fixture](../tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_render/README.ru.md), [урок C89](../examples/embedding/scene3d_path_device/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_render flashVM/tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as
```

Приёмка [GitHub Actions 51888932145](https://github.com/bhgv/flashVM/actions/runs/51888932145), Linux x86-64 и ARM64, player-images. На каждой архитектуре: 7 ранних геометрических, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 445 пакетных SWF/AVM2/worker (427 прошли, 18 явно пропущены с кодом 77, 0 ошибок), 272 теста растра/контуров/масок/viewport и 13 тестов C ABI и уроков. 89 пар интерпретатор/JIT (79 timeline, 6 ввод, 4 растр); 14 нативных входов при каждом JIT-прогоне растра без fallback. В 14 контрольных точках для двух viewport хоста оба пути растра совпали полностью по RGBA; проверены наклон, кривая, near-пересечение, скрытая плоскость, маска, scrollRect, фон и 2D-сосед. Урок C89 сверил 6 вершин, границы 10.000 8.000 13.000 14.000 и попадание 1. Проверены 26 страниц справочника и уроков, история и команды. Пропущенные тесты не считаются пройденными.

Не завершены перспективные обводки, текстуры, градиенты, текст, BitmapData.draw, пространственная Scale9, drag, специальные состояния кнопок, смешанный Loader и Stage3D/AGAL. API захвата путей без размеров поверхности пока возвращает UNSUPPORTED для пространственного узла.

## 0.2522 — R06 · Перспективная геометрия заливок

[C ABI](FVM_SCENE3D_PROJECT_FILL_PATH.ru.md) принимает локальный путь с линиями, квадратичными и кубическими кривыми, отсекает до перспективного деления и возвращает независимый путь сцены. Адаптивное разбиение де Кастельжо ограничено по точности и объёму работы. Правило заливки остаётся у вызывающего; ошибки не изменяют исходный путь и слот результата.

[Регрессия](../tests/avm2_scene3d_path.cpp), [урок C89](../examples/embedding/scene3d_path/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_path
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_path$' -V
```

Приёмка [GitHub Actions 51887535883](https://github.com/bhgv/flashVM/actions/runs/51887535883): Linux x86-64 и ARM64, профиль player-images. На каждой архитектуре независимые числовые проверки 851 точки прямоугольника и 2004 выборок двух кривых при отражении, плюс отсечение кривых за глазом, правила заливки, бюджет и атомарность ошибок. 7 ранних геометрических, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 444 пакетных SWF/AVM2/worker (427 прошли, 17 пропущены с кодом 77, 0 ошибок), 272 теста растра/контуров/масок/viewport, 12 тестов C ABI и уроков. 85 пар интерпретатор/JIT (79 timeline, 6 ввод); проверены числовые трассы 13 и 1444 строк и 6 страниц документации. Урок проверил 6 вершин, границы 1.500 -1.000 3.000 1.000 и попадание 1.

Это числовая геометрия заливок, пока без подключённого перспективного вывода display list, текстур, обводок и Stage3D.

## 0.2521 — R06 · Реальный пространственный ввод AVM2

[C ABI собственных контуров](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.ru.md) и [локальной точки](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md) переиспользуют общие числовые и геометрические операции. [Выбор цели AS3](AVM2_SPATIAL_INPUT.ru.md) проверяет пространственные контуры, маски, viewport предка и hitArea в порядке отрисовки. MouseEvent.localX/Y и SWF10+ mouseX/Y учитывают камеру, getObjectsUnderPoint использует ту же геометрию. Плоские цепочки, старые свойства SWF9 и путь AVM1 сохранены. Для плоского ввода также исправлен допуск потомка через viewport предка без соседней маски.

[Нативная регрессия](../tests/avm2_scene3d_hit.cpp), [runner реального ввода](../tests/avm2_scene3d_input.cpp), [SWF10 AS3](../tests/fixtures/avm2/spatial_input/SpatialInputMovie.as), [SWF9 AS3](../tests/fixtures/avm2/spatial_input/FlatInputMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_input/README.ru.md), [урок C89](../examples/embedding/scene3d_input/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_scene3d_input
ctest --test-dir build-r04 -V -R '^flashvm_tests_avm2_scene3d_hit$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_input flashVM/tests/fixtures/avm2/spatial_input/SpatialInputMovie.as \
  flashVM/examples/actionscript/swf10_spatial_input/SpatialInputTutorial.as
```

Приёмка [GitHub Actions 51887049257](https://github.com/bhgv/flashVM/actions/runs/51887049257), Linux x86-64 и ARM64, профиль player-images: на каждой архитектуре 6 ранних геометрических, 42 целевых AVM2, 6 старых Transform/цвет/C тестов, 443 пакетных SWF/AVM2/worker (426 прошли, 17 пропущены с кодом 77, 0 ошибок), 271 тест растра/контуров/масок/viewport и 11 тестов C ABI/уроков. 79 пар интерпретатор/JIT для timeline и 6 пар реального ввода SWF10/SWF9 и урока (оба варианта ASC); JIT входил в нативный код 25–28 раз в каждом тесте ввода без интерпретаторного fallback. Независимые числовые трассы displayobject_z (13 строк) и perspective_projection (1444 строки) совпали с допуском 1e-6. Проверены 26 изменённых страниц справочника и уроков, история и команды. Пропущенные внешние fixtures не считаются пройденными.

Перспективный вывод, пространственный drag, специальные состояния кнопок, точные попадания bitmap/text, Scale9, экранные обводки и смешанные версии Loader ещё не завершены. Проверка проводилась нативными событиями хоста, а не физическим устройством.

## 0.2520 — R06 · Однородное отсечение прямоугольника

[Числовой C ABI](FVM_SCENE3D_CLIP_RECT.ru.md) отсекает прямоугольник локальной плоскости z=0 до деления по положительной глубине W+Z/focal и четырём краям сцены. Возвращает до девяти вершин с local_x/y, stage_x/y и depth. Сохраняет локальный обход, допускает вырожденную геометрию, пустую область и не использует выделения или контекст. При численно ненадёжной проекции выход неизменен. Это подготовка общего API для вывода, а не изменение обычных точечных запросов или растра.

[Нативная регрессия](../tests/avm2_scene3d_clip_rect.cpp), [урок C89](../examples/embedding/scene3d_clip_rect/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_clip_rect
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_clip_rect$' -V
```

**Приёмка:** [GitHub Actions 51885077919](https://github.com/bhgv/flashVM/actions/runs/51885077919) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 6 ранних числовых проверок/C ABI, 42 целевых теста AVM2/3D, 6 регрессий прежнего Transform/C, 442 общих теста AVM2/SWF/worker/channel/mutex (426 прошли, 16 пропущены профилем, 0 ошибок), 271 тест формы/контуров/масок/областей показа/обводок/растра (все прошли) и 10 проверок C API и уроков встраивания. Новый нативный тест отсечения проверяет 2491 точку независимой сетки принадлежности, максимальный многоугольник из девяти вершин, пересечения глаза/viewport, вырожденный/пустой результат и атомарность проверки ошибок. Урок C89 вывел шесть вершин и границы сцены (1.500, -1.000, 3.000, 1.000). Все 79 пар интерпретатор/JIT прошли, во всех запусках JIT были нативные входы. Оригинальные Copy2D/Copy3D 13 строк и полный perspective_projection 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Относительные ссылки и якоря строк проверены в 8 изменённых страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

API пока не включён в отрисовку, произвольные target-границы, маски или реальный ввод. Порог глаза выбирает вызывающая сторона; соответствие границы Adobe Player не подтверждено.

## 0.2519 — R06 · Пространственные границы сцены

[Общий C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md) независимо проецирует локальные прямоугольники клипа и каждого пространственного потомка. [Прямые числовые границы](FVM_SCENE3D_PROJECT_BOUNDS.ru.md) допускают видимую плоскость с ребра. Для SWF10+ [getBounds(stage), getRect(stage), hitTestPoint(false) и hitTestObject](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md) используют общую реализацию для хоста, интерпретатора и JIT. Плоские цепочки, SWF9 и AVM1 сохраняют прежний путь. Пустая/скрытая область даёт нули, пересечение глаза — отказ, выходы C API сохраняются при отказе.

[Нативная регрессия](../tests/avm2_scene3d_bounds.cpp), [AS3 тест](../tests/fixtures/avm2/swf10/SpatialBoundsMovie.as), [урок C89](../examples/embedding/scene3d_bounds/README.ru.md), [урок AS3](../examples/actionscript/swf10_spatial_bounds/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_bounds flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_bounds$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBoundsMovie.as \
  flashVM/examples/actionscript/swf10_spatial_bounds/SpatialBoundsTutorial.as
```

**Приёмка:** [GitHub Actions 51884270588](https://github.com/bhgv/flashVM/actions/runs/51884270588) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 5 ранних числовых проверок/C ABI, 41 целевой тест AVM2/3D, 6 регрессий прежнего Transform/C, 441 общий тест AVM2/SWF/worker/channel/mutex (425 прошли, 16 пропущены профилем, 0 ошибок), 271 тест формы/контуров/масок/областей показа/обводок/растра (все прошли) и 9 проверок C API и уроков встраивания. 79 пар интерпретатор/JIT, во всех запусках JIT были нативные входы. Оригинальные Copy2D/Copy3D 13 строк и полный perspective_projection 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Новый урок C89 вывел края проекции (160.000, 210.000, 210.000, 260.000), 2D (220.000, 270.000, 320.000, 370.000). Относительные ссылки и якоря строк проверены в 28 изменённых страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Локальные прямоугольники кривых и обводок дают консервативное приближение, не точную границу растра. Произвольные target-координаты, отсечение глаза/viewport, Scale9, экранные толщины обводок, маски для точных видимых границ, растеризация и ввод остаются открытыми.

## 0.2518 — R06 · Пространственное попадание в форму

[hitTestPoint(x,y,true)](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) для SWF 10+ вызывает [общий C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md). Каждый пространственный узел проверяется в собственной локальной плоскости; прежний 2D-путь, SWF9 и AVM1 сохранены. Заливки, обычные обводки положительной толщины, проверки масок и scrollRect используют одну проекцию. Скрытая плоскость не исключает независимо преобразованных потомков. При отказе C API сохраняет выход. Сложные функции общие для интерпретатора, JIT и хоста.

[Нативная регрессия](../tests/avm2_scene3d_hit.cpp), [AS3-тест](../tests/fixtures/avm2/swf10/SpatialShapeMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_hit/README.ru.md), [урок C89](../examples/embedding/scene3d_hit/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_hit$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialShapeMovie.as \
  flashVM/examples/actionscript/swf10_spatial_hit/SpatialHitTutorial.as
```

**Приёмка:** [GitHub Actions 51883052663](https://github.com/bhgv/flashVM/actions/runs/51883052663) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 4 ранних числовых проверки/C ABI, 40 целевых тестов AVM2/3D, 6 регрессий прежнего Transform/C, 440 общих тестов AVM2/SWF/worker/channel/mutex (424 прошли, 16 пропущены профилем, 0 ошибок), 271 тест формы/контуров/масок/областей показа/обводок/растра (все прошли) и 8 проверок C API и уроков встраивания. 74 компиляции ASC и 75 пар интерпретатор/JIT, во всех запусках JIT были нативные входы. Оригинальные Copy2D/Copy3D 13 строк и полный perspective_projection 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Ссылки и якоря проверены в 22 страницах справки/уроков; исправлены старые якоря строк блоков кадров, инициализаторов, управления сценой и обводок. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Hairline, pixelHinting и необычная обводка пока используют прежнюю affine-проверку. shapeFlag=false, hitTestObject, пространственная Scale9, границы объектов, растр, специальные проверки текста/битмапов и реальный ввод не закончены. Набор аналитических трасс не подтверждает полную совместимость Player.

## 0.2517 — R06 · Подготовленная проекция плоскости и границы

Четыре новых C89-вызова [подготовленной плоскости](FVM_SCENE3D_PLANE_PREPARE.ru.md) переиспользуют числовой слой проекции: подготовка, прямой и обратный расчёт точки, границы целиком видимого прямоугольника. Матрица и камера не удерживаются; четыре строки double независимы от источников, а W и Z/focal вычисляются раздельно для проверки близости глаза. Сжатая ось Z допустима; плоскость через глаз отклоняется. Все выходы сохраняются при отказе. Старый API точки xyz и его порядок вычислений не изменены.

[Нативная регрессия](../tests/avm2_scene3d_plane.cpp), [урок C89](../examples/embedding/scene3d_plane/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_plane flashvm_tests_avm2_scene3d_math
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_(plane|math)$' -V
```

**Приёмка:** [GitHub Actions 51881472636](https://github.com/bhgv/flashVM/actions/runs/51881472636) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 3 ранних числовых проверки/C ABI, 39 целевых тестов AVM2/3D, 6 регрессий прежнего Transform/C, 439 общих тестов AVM2/SWF/worker/channel/mutex (423 прошли, 16 пропущены профилем, 0 ошибок), 7 проверок C API и уроков встраивания. Новый урок C вывел границы (160.000, 204.545, 200.000, 235.000), точку сцены (176.923, 217.308) и локальную (40.000, 20.000). 70 компиляций ASC, 71 пара интерпретатор/JIT с ненулевым числом нативных входов в каждом запуске JIT. Оригинальные Copy2D/Copy3D 13 строк и полный perspective_projection 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Ссылки и якоря строк проверены в 16 страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Это числовые границы прямоугольника, а не произвольного объекта или поддерева. Отсечение многоугольником, raster, маски, фактическое попадание и ввод не реализованы этой серией.

## 0.2516 — R06 · Пространственные запросы координат

[Снимок проекции C ABI](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) читает мировую матрицу и ближайшую камеру в том же обходе живого дерева, сохраняя смещения scrollRect. Проверка поз без callback оставляет точный исходный double affine-путь для полностью плоской цепочки. [DisplayObject.localToGlobal/globalToLocal](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют общую проекцию и обратный луч в SWF 10; новые local3DToGlobal/globalToLocal3D проверяют версию при прямом, динамическом вызове и привязке функции. Запрос не меняет позу и камеру. Отказ числовой проекции или пересечения даёт NaN x/y.

[Нативная регрессия](../tests/avm2_scene3d_points.cpp), [AS3-тест](../tests/fixtures/avm2/swf10/SpatialPointMovie.as), [проверка SWF9](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md), [урок C89](../examples/embedding/scene3d_points/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_points flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_points$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialPointMovie.as \
  flashVM/examples/actionscript/swf10_spatial_points/SpatialPointTutorial.as
```

**Приёмка:** [GitHub Actions 51880479794](https://github.com/bhgv/flashVM/actions/runs/51880479794) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 38 целевых тестов AVM2/3D, 6 регрессий прежнего Transform/C, 438 общих тестов AVM2/SWF/worker/channel/mutex (422 прошли, 16 пропущены профилем, 0 ошибок), 6 проверок C API и уроков встраивания. 70 независимых компиляций ASC (с оптимизацией и без), 71 пара интерпретатор/JIT с ненулевым числом нативных входов в каждом запуске JIT. Оригинальные Copy2D и Copy3D: 13 строк трассы; полный `perspective_projection`: 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Относительные ссылки и якоря строк проверены в 38 изменённых страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Проекция проверяется аналитическими значениями и обратным проходом, а не оригинальной числовой трассой Flash для произвольных 3D-запросов. Камера отдельных цепочек и неопределённые пересечения пока предварительные. Растр, пространственные границы, hit testing, маски и ввод мыши/drag ещё не закончены.

## 0.2515 — R06 · Атомарное копирование пространственного Transform

[DisplayObject.transform](AVM2_DISPLAYOBJECT_TRANSFORM.ru.md) с SWF 10 использует новый [C API копирования](FVM_SCENE3D_CLIP_COPY_TRANSFORM.ru.md), общий для интерпретатора и JIT. Сохраняет прежний SWF 9/AVM1 путь. Матрица (включая состояние знаковых масштабов и углов), affine и локальный цвет копируются в независимую цель; 2D-источник удаляет прежнюю 3D-позу. Дети, родитель и локальная камера цели не меняются. Самоприсваивание не меняет живую Matrix3D. Общая транзакция восстанавливает обе карты при отказе выделения; старую обратную ссылку отвязывает только успешная последняя публикация позы. Геттеры источника могут запускать скрипт до транзакции; явные побочные эффекты сохраняются.

[Нативная регрессия](../tests/avm2_scene3d_copy.cpp) проверяет обе транзакции с инъекцией отказов, GC, независимость, чужой контекст и исключение геттера. [AS3 SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as), [общий 2D-ролик SWF 9/10](../tests/fixtures/avm2/swf9_spatial_gate/FlatTransformCopyMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_copy/README.ru.md), [урок C89](../examples/embedding/scene3d_copy/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_copy flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_copy$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as \
  flashVM/examples/actionscript/swf10_spatial_copy/SpatialCopyTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_transform_copy_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

**Приёмка:** [GitHub Actions 51878674863](https://github.com/bhgv/flashVM/actions/runs/51878674863) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 37 целевых тестов AVM2/3D, 6 регрессий прежнего Transform/C, 437 общих тестов AVM2/SWF/worker/channel/mutex (421 прошёл, 16 пропущены профилем, 0 ошибок), 5 проверок C API и уроков встраивания. 66 независимых компиляций ASC (с оптимизацией и без), 67 пар интерпретатор/JIT с ненулевым числом нативных входов в каждом запуске JIT. Оригинальные Copy2D и Copy3D из `geom_transform`: 13 строк трассы; полный `perspective_projection`: 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Относительные ссылки и якоря строк проверены в 24 изменённых страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Независимый эталон Copy2D/Copy3D подтверждает числовое копирование матрицы, **не весь geom_transform**. Сохранение камеры назначения — выбранная политика до дополнительных сведений о Flash. Проекция точки, обратное преобразование, спроецированный вывод, границы, маски, попадания и Stage3D остаются открыты.

## 0.2514 — R06 · Привязка перспективной камеры

[Transform.perspectiveProjection](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) использует пять новых функций C89 в обоих движках. Заданные параметры копируются, чтения возвращают отдельные живые обёртки одной цели. У Stage и корня отдельные неявные камеры; у обычного клипа без локального назначения null. Удаление не создаёт камеру через старую обёртку; новая камера видна через неё. Присваивание не переводит affine в 3D. Выходы C API хранятся у вызывающего; атомарная публикация и GC проверяются с инъекцией отказа выделения. Исправлена проверка нативного Stage в общем Transform. Сложное вычисление угла/фокуса и поиск ближайшей камеры выполняются в C API, а не дублируются в JIT.

[Нативный тест](../tests/avm2_scene3d_projection.cpp), [ролик](../tests/fixtures/avm2/swf10/AttachedProjectionMovie.as), [урок AS3](../examples/actionscript/swf10_attached_projection/README.ru.md), [урок C89](../examples/embedding/scene3d_projection/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_projection$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/AttachedProjectionMovie.as \
  flashVM/examples/actionscript/swf10_attached_projection/ProjectionTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_perspective_projection_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

Приёмка: [GitHub Actions 51876279928](https://github.com/bhgv/flashVM/actions/runs/51876279928), Linux x86-64 и ARM64, **на каждой архитектуре**: 36 целевых нативных тестов; общий набор 420 прошли, 16 пропущены, 0 отказов из 436 (прежние ограничения профиля); 56 явно отмеченных компиляций ASC и 57 пар интерпретатор/нативный JIT (включая нативный smoke-тест таймлайна). JIT выполнял машинный код без неожиданных fallback. Полный неизменённый исходник Ruffle `perspective_projection` и эталон из 1444 строк ревизии `02ba23c03a2c777d05ccc74af0cd5d733a23aebd` совпали в двух режимах оптимизации ASC и двух движках на обеих архитектурах. Отдельно включаемый компаратор сохраняет количество строк, нечисловой текст и пунктуацию точно; конечные числа сравниваются с относительным/абсолютным допуском 1e-6. Все четыре проверки C89 ABI/учебников прошли; проверены относительные пути и номера строк в 33 изменённых справках/учебниках. Дополнительный прогон прежнего Transform: [GitHub Actions 51876792170](https://github.com/bhgv/flashVM/actions/runs/51876792170) — шесть тестов на каждой архитектуре (матрица/цвет, откат выделений и прежний C ABI).

Открыты точные крайние случаи Flash при resize/noScale и неконечных аргументах; конечная валидация также применяется к автономным камерам. Не заявляется полная совместимость Flash. Не выполнены полное копирование Transform, преобразование точки с перспективой, спроецированный вывод, границы, маски, попадания и Stage3D.

## 0.2513 — R06 · Двусторонние пространственные масштабы и повороты

[Скаляры DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md)
используют C89 ABI [чтения масштаба](FVM_SCENE3D_CLIP_GET_SCALE.ru.md),
[записи масштаба](FVM_SCENE3D_CLIP_SET_SCALE.ru.md),
[чтения угла](FVM_SCENE3D_CLIP_GET_ROTATION.ru.md) и
[записи угла](FVM_SCENE3D_CLIP_SET_ROTATION.ru.md) в обоих движках.
В SWF 10 доступны фиксированные неперечисляемые scaleZ/rotationX/Y/Z;
вызывающий SWF 9 их не видит. RotationZ — псевдоним rotation в прежнем
2D-пути; scaleZ и rotationX/Y переводят локальную affine в 3D при записи.
Ресурс живой матрицы хранит заданные скаляры, знаки масштабов, сдвиг осей
и направления вырожденных столбцов. Поворот Rz*Ry*Rx в градусах.
Внешняя правка линейных коэффициентов сбрасывает состояние, правка
только переноса сохраняет. Контракт числового Matrix3D.decompose не изменён.
Общие проверка конечности, атомарная публикация affine/позы и GC.

[Нативная регрессия](../tests/avm2_scene3d_translation.cpp) проверяет
значения масштабов/углов по умолчанию, перевод, отрицательные и нулевые
масштабы, нормирование углов, совпадение осей, сдвиг, однородную строку,
отказы выделения и GC. [SWF-тест](../tests/fixtures/avm2/swf10/SpatialBasisMovie.as),
[урок AS3](../examples/actionscript/swf10_spatial_basis/README.ru.md)
и [урок C89](../examples/embedding/scene3d_clip/README.ru.md) показывают
тот же контракт. Повторить в профиле player-images:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBasisMovie.as \
  flashVM/examples/actionscript/swf10_spatial_basis/SpatialBasisTutorial.as
```

Приёмка: [GitHub Actions 51873680510](https://github.com/bhgv/flashVM/actions/runs/51873680510)
на Linux x86-64 и ARM64, профиль player-images. На каждой архитектуре:
35 целевых тестов прошли (входят в широкий пакет); 419 прошли, 16 штатно
пропущены, 0 ошибок из 435 регрессий. 50 обозначенных компиляций ASC и
51 пара исполнений интерпретатор/JIT (включая обе оболочки независимого
числового эталона displayobject_z). SWF-тест базиса имел 18 нативных входов,
урок — три, с обеими настройками ASC на обеих архитектурах. Три проверки
C89 геометрии/API/уроков прошли, включая восстановление масштаба со знаком
после поворота. Проверены относительные пути и номера строк в 38 изменённых
страницах справочников и уроков. Нативный запуск Windows и Android в этой
серии не проверялся.

Остаётся проверить точное внешнее поведение Flash при произвольных знаках,
переводе при значениях по умолчанию, сдвиге, вырожденных матрицах и совпадении
осей. Назначение всего Transform, камера, перспективная растеризация,
границы, маски, ввод и семантика Stage/Loader открыты.
Исходный графический сценарий displayobject_z всё ещё не принят.
R06 открыт: реализованы числовые скаляры, а не полная поддержка Player 10/13.

## 0.2512 — R06 · Двусторонний перенос DisplayObject

[DisplayObject.x/y/z](AVM2_DISPLAYOBJECT_Z.ru.md) использует общие операции C89
[чтения](FVM_SCENE3D_CLIP_GET_TRANSLATION.ru.md) и
[записи](FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md). Чтение Z без позы возвращает
ноль без перехода; запись Z, даже нуля, переводит текущую affine в 3D.
Пространственная запись сохраняет остальные коэффициенты и живую привязку.
Для X/Y без позы используется прежний путь. Интерпретатор и JIT используют
единый барьер публикации. Преобразование в Number выполняется до выбора
текущей привязки; отказ пространственной записи сохраняет прежнюю позу.
В SWF 9 новый фиксированный член z недоступен. Stage отклоняет запись z.

[Нативная регрессия](../tests/avm2_scene3d_translation.cpp) охватывает переход,
атомарность отказов выделения, GC, идентичность матрицы и чтение координат.
[SWF-тест](../tests/fixtures/avm2/swf10/SpatialTranslationMovie.as),
[урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md) и
[урок C89](../examples/embedding/scene3d_clip/README.ru.md) показывают
скалярный и матричный пути. Тест SWF 9 проверяет динамическую видимость
и рефлексию. Версия вызывающего передаётся также при поиске через with;
прежние тесты кнопок явно выбирают профиль SWF 9.

Числовая часть внешнего эталона displayobject_z из Ruffle (ревизия
02ba23c03a2c777d05ccc74af0cd5d733a23aebd) проверяется
[отдельным сценарием](../tests/fixtures/avm2/swf10/run_displayobject_z_trace.py)
без графической сцены и настройки Stage.scaleMode. Исходный полный ролик
вернул [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) (-5) в обоих движках. Сценарий сохраняет исходный
числовой метод и весь эталонный trace; обе оболочки документа (Sprite и
MovieClip) прошли числовую проверку. Полный ролик не принят; путь настройки Stage.scaleMode требует отдельной
диагностики.

Повторить из корня репозитория после настройки профиля player-images
из [урока AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTranslationMovie.as
git -C ruffle-asc sparse-checkout add tests/tests/swfs/avm2/displayobject_z
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline --movieclip-wrapper
```

Приёмка: [GitHub Actions 51871686449](https://github.com/bhgv/flashVM/actions/runs/51871686449)
на Linux x86-64 и ARM64, профиль player-images. На каждой архитектуре:
35 целевых тестов прошли (они входят в широкий пакет); 419 прошли,
16 штатно пропущены, 0 ошибок из 435 регрессий. 46 независимых компиляций
ASC (SWF 9 и 10, обе настройки оптимизации) дали 92 исполнения интерпретатором
и JIT на архитектуру: JIT использовал нативные входы без откатов в интерпретатор.
Тест переноса имел 9 нативных входов с обеими настройками ASC на обеих
архитектурах. Три проверки C89 геометрии/API/уроков прошли. Проверены
относительные пути и номера строк исходников в 30 изменённых страницах
справочников и уроков. Нативная сборка Windows и Android в этой серии не проверялась.

Открыты синхронизация масштабов и поворотов, привязка камеры, назначение всего
Transform, перспективная растеризация, границы, маски, ввод и семантика
Stage/Loader. Политика конечных пространственных значений указана явно;
совместимость нестандартных неконечных аргументов с Flash Player и внешние
сравнения изображений не установлены. R06 открыт.

## 0.2511 — R06 · Живые привязки Matrix3D через общий C ABI

[Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) возвращает тот же
привязанный объект. Второй владелец отклоняется (#2189), отвязанную
матрицу допустимо привязать снова. Чтение rawData/position, clone() и
относительные матрицы остаются независимыми копиями. Общие C89-функции
[привязки](FVM_SCENE3D_CLIP_BIND_MATRIX3D.ru.md),
[чтения](FVM_SCENE3D_CLIP_GET_MATRIX3D.ru.md) и
[записи](FVM_SCENE3D_MATRIX3D_SET.ru.md) обслуживают оба движка AVM2 и хосты.
Типизированные, динамические и связанные вызовы используют общий барьер
записи. Числовые set_pose/set_transform сохраняют независимость копий.
При отказе выделения сохраняются обе ссылки, affine и коэффициенты.
Полный и фоновый GC обходят обе ссылки и удаляют недостижимый цикл.

[Нативная регрессия](../tests/avm2_scene3d_attachment.cpp) перебирает границы
выделения, чужие контексты, числовые привязки/очистку, флаг вывода и оба GC
при обоих режимах строк. [SWF-тест](../tests/fixtures/avm2/swf10/MatrixAttachmentMovie.as),
[урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md) и
[урок C89](../examples/embedding/scene3d_clip/README.ru.md) показывают живую
идентичность, правку, независимые копии и отвязку. Повторение — по командам
ASC серии 0.2509 и в новых справочниках.

[Прогон GitHub Actions 51863740599](https://github.com/bhgv/flashVM/actions/runs/51863740599)
подтвердил начальную реализацию на Linux x86-64 и ARM64: по 418 успешных
из 434, 16 пропущенных, 0 ошибок, 34 целевых программы C++, три проверки
C89 и 80 запусков ASC/SWF на каждой архитектуре. Включён неизменённый
[TransformBasics](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics)
с зафиксированным выводом. Оба режима оптимизации ASC и оба движка совпали
с эталоном. Локальная среда была недоступна.

[Итоговая приёмка 51865631206](https://github.com/bhgv/flashVM/actions/runs/51865631206)
повторила все количества на обеих архитектурах с расширенным SWF-тестом
композиции/повторного входа через callback, новым уроком C89 живой записи
и документацией RU/EN. C-пример вывел live 80.000 20.000; оба движка
с обеими оптимизациями совпали с полной трассой тестов. Проверены пути
и номера строк 67 изменённых справочников и уроков. Генератор индексов
исходников определил 10 страниц текущей серии для обновления; несвязанные
страницы не изменяются.

Открыты обратная синхронизация скаляров с Matrix3D, присоединённая камера,
копирование Transform, перспективный вывод, viewport и попадание ввода;
весь geom_transform ещё не принят. Завершена часть привязок, но не весь
R06 и не весь профиль SWF 10.


## 0.2510 — R06 · Переходы Transform через null и текст Matrix3D

[Transform.matrix](AVM2_TRANSFORM_MATRIX.ru.md) в SWF 10 при записи null
поднимает локальную 2D-матрицу до Matrix3D; уже пространственная поза
не изменяется. [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) при
null сбрасывает локальную affine к единичной. Обе операции используют
существующий C89 ABI для преобразования и транзакционной записи. Два null
в независимом числовом API по-прежнему сохраняют affine. Поведение SWF 9
не изменено.

Строковое приведение Matrix3D теперь выдаёт [object Matrix3D];
getRelativeMatrix3D(null) — TypeError #2007 с точным текстом из
[эталона TransformBasics](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics).
Переходы сверены с
[записью geom_transform](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/geom_transform/output.txt).
Это частичное исправление, не приёмка всего внешнего корпуса: живое владение
Matrix3D, скаляры, камера, копирование Transform и вывод остаются открыты.

[Тест SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as),
[SWF 9](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as) и
[урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md)
проверяют новые переходы, текст и прежнюю ошибку SWF 9. Исходники
подготовлены через GitHub после отключения локальной среды. Воспроизводимая
проверка — сборка ASC и запуск в обоих движках по командам серии 0.2509.

[Прогон GitHub Actions 51861147601](https://github.com/bhgv/flashVM/actions/runs/51861147601)
подтвердил на Linux x86-64 и ARM64 по 417 успешных проверок из 433,
16 пропущенных, 0 ошибок; отдельно 33 программы C++ и три проверки C89,
72 запуска ASC/SWF в каждом профиле. У всех проверенных JIT-запусков были
нативные входы. Проверены относительные ссылки и номера строк 12 страниц
справочников и уроков; генератор ссылок не потребовал исправлений этих страниц.
Старые несвязанные страницы не переформатировались. Локальная сборка этой серии
не проводилась из-за отключения среды; подтверждение получено в CI.


## 0.2509 — R06 · Пространственный Transform AS3 и атомарные переходы 2D/3D

В SWF 10 [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) и
[Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.ru.md)
работают через общее нативное состояние клипа и C89 API в обоих движках.
Адаптер учитывает версию контейнера вызывающего ABC, обслуживает типизированные,
динамические обращения и связанные методы, сообщает о неперечисляемых
фиксированных членах и отклоняет новые члены для SWF 9.

[fvm_scene3d_clip_set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) копирует
все 16 коэффициентов binary32 и синхронизирует непроецированную affine XY
одной операцией. Неверный вход или отказ выделения сохраняют обе матрицы.
Запись affine удаляет пространственную копию; запись null удаляет позу,
сохраняя текущую XY. Независимый числовой set_pose сохраняет прежний контракт.
AS3 matrix возвращает null при явной позе, matrix3D — свежую управляемую копию
либо null.

[fvm_scene3d_clip_relative_pose](FVM_SCENE3D_CLIP_RELATIVE_POSE.ru.md) вычисляет
inverse(target_world) * source_world для реальных нативных клипов с учётом
начала содержимого scrollRect. Выходы C транзакционны. Адаптер AS3 выдаёт null
при отсутствии пространственной позы у источника и предков. Оба новых
C-вызова используют прежнее нативное хранилище и проверенную математику
без дублирования арифметики JIT.

[Нативная регрессия](../tests/avm2_scene3d_clip.cpp) проверяет смешанную
иерархию, относительные координаты, вырожденную и чужую цели, отказ выделения
на каждой границе первой записи, замены позы и возврата в 2D; очистка
сохраняет текущую affine. [SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as)
проверяет типизированные и динамические обращения, связанный метод, рефлексию
и исключения. [SWF 9](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as)
проверяет отсутствие новых членов, рефлексию и ошибки доступа. Оба компилируются
ASC с оптимизацией и без и запускаются в интерпретаторе и нативном JIT.
[Урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md) и
[урок C89](../examples/embedding/scene3d_clip/README.ru.md) включают ожидаемый
вывод, правила владения и отдельные ссылки на API на двух языках.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_avm2_timeline flashvm_examples_embedding_scene3d_clip_main
ctest --test-dir build-r06 -R '^(flashvm_tests_avm2_scene3d_clip|flashvm_examples_embedding_scene3d_clip_main)$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline --swf-version 9 flashVM/tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as
```

В уроке указана зафиксированная ревизия ASC. Affine XY не является
перспективной отрисовкой. Открыты взаимная синхронизация скаляров, копирование
всего Transform, привязка камеры, точная семантика null и относительного
scrollRect/Stage в Player, проецированные пиксели/границы/маски/ввод,
смешанные версии Loader и сериализация. R06 не завершён.

На локальном x86-64 прошли 33 программы регрессии C++, 56 запусков
компилированных SWF 10 (включая закреплённые Vector-тесты), четыре запуска
SWF 9 и 12 запусков трёх уроков AS3 в обоих движках и вариантах оптимизации.
Итого 72 запуска ASC/SWF. Для новых SWF 10, SWF 9 и урока пространственного
дерева нативных входов соответственно 7, 6 и 3 на запуск JIT; подмены
интерпретатором не было. Строгая компиляция C90/C++98 прошла, урок C89
напечатал relative 5.000 7.000 0.000, fallback 50.000 20.000, reset 10.000 20.000.
Два новых символа C ABI проверены через nm.

Дополнительно новые нативные операции и C++-регрессия отдельно прошли
ASan/UBSan при линковке с остальной headless-библиотекой без инструментирования
(проверка утечек отключена).

**Открытая проверка совместимости.** Внешний эталон
[TransformBasics из Shumway/Ruffle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics) компилировался ASC с
оптимизацией и без и выполнялся в обоих движках. Все четыре сравнения трасс
с оригинальным Player выявили различия. Текущая реализация принимает одну
Matrix3D для двух клипов, так как сохраняет снимки; в Player повторная привязка
вызывает ArgumentError #2189. Преобразование Matrix3D в строку выдаёт
[object Object] вместо [object Matrix3D]; текст TypeError для null цели отличается
(код #2007 проверен нашим тестом). После успешной повторной установки второй
объект получает пространственную позу, тогда как эталон после отказа возвращает
null. Поэтому этот корпус пока не считается пройденным; нужна привязка
управляемого Matrix3D к одному владельцу, обновление при изменении матрицы
и точное строковое представление. Это четыре дополнительных сравнительных
запуска сверх 72 успешно проверенных.

[Проверка GitHub Actions 51858675041](https://github.com/bhgv/flashVM/actions/runs/51858675041)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 433 проверок прошли 417, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.
Дополнительно на каждой архитектуре прошли 72 положительных сравнения трасс
ASC/SWF и три проверки C89 API и уроков. Описанные выше четыре сравнения
TransformBasics остаются отдельными непройденными локальными проверками.

## 0.2508 — R06 · Снимки позы нативного клипа и пространственная цепочка предков

Три новые [операции C89](SCENE3D_CLIP.ru.md) связывают числовой пространственный
слой с реальными нативными узлами MovieClip: [`fvm_scene3d_clip_set_pose`](../include/flashvm/scene3d.h#L126),
[`fvm_scene3d_clip_get_pose`](../include/flashvm/scene3d.h#L134), [`fvm_scene3d_clip_world_pose`](../include/flashvm/scene3d.h#L148).
[Общая реализация](../src/capi/scene3d_clip.cpp) сохраняет независимую управляемую
копию Matrix3D в трассируемом закрытом состоянии клипа. Публикация атомарна;
после удаления ссылки следующие числовые запросы используют текущую affine.
Указатель вызывающего или изменяемая матрица скрипта не удерживается.

Мировая композиция обходит физические родительские связи, включает обычные
аффинные узлы, учитывает смещение содержимого scrollRect до пространственной
проекции, сообщает о наличии явной позы и отклоняет неверные, циклические
и чрезмерно длинные цепочки. Матрица binary32 и флаг записываются только
при успехе. Прежний аффинный вывод пока намеренно не изменён. Обычное
чтение affine сохраняет прежнюю семантику преобразования свойств и callback.

[Регрессия живого дерева](../tests/avm2_scene3d_clip.cpp) проверяет создание
реальных родителя и потомка, владение копией, смешанную иерархию, учёт Z при
смещении области показа, обратный выбор, трассируемые строки GC, откат при
отказе выделения для первой записи и замены, чужие контексты, неверные и
циклические цепочки, очистку и отсоединение. Строгая компиляция C++98 с
предупреждениями как ошибками прошла. [Урок C89 на русском](../examples/embedding/scene3d_clip/README.ru.md)
и [английском](../examples/embedding/scene3d_clip/README.md) печатает
pose 1 stage 70.000 43.500, затем pose 0 stage 40.000 37.000. Для трёх новых
функций есть отдельные справочные страницы RU/EN со ссылками на исходники,
урок, указатель API и каталог примеров.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_clip_main flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_clip|scene3d_api)|flashvm_examples_embedding_scene3d_(clip|pick)_main)$' -V
```

Локальный x86-64 headless: прошли 33 теста C++, числовой тест ABI C90, оба
урока C89 и 60 запусков SWF, сгенерированных компилятором. Три новых символа
имеют неискажённые C-имена. Для нового нативного запроса нет отдельной
реализации интерпретатора и JIT; будущая диспетчеризация AS3 вызывает тот же
API. Прежние регрессии нативного JIT AVM2 повторены, а не заменены числовыми
проверками.

Остаются согласованные скаляры DisplayObject и Transform.matrix3D, привязка
перспективы, версии AS3, спроецированные пиксели, границы и попадание ввода.
Пространственная поза пока влияет только на новый числовой запрос, не на
вывод или прежний Transform.matrix. Перенос позы и Stage полностью не
приняты. R06 открыт.

[Проверка GitHub Actions 51856154725](https://github.com/bhgv/flashVM/actions/runs/51856154725)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре **из 433 проверок прошли 417, пропущено 16, ошибок нет**.
Прежние регрессии AVM2 подтвердили нативный JIT. Отдельный тест C ABI и
оба урока C89 также прошли на обеих архитектурах.

Документация дополнена [пофункциональным справочником геометрии](AVM2_SWF10_GEOMETRY_REFERENCE.ru.md):
41 конструктор и метод, каждый на русском и английском (82 страницы).
Указаны сигнатура, параметры, результат, изменения состояния, ошибки, владение,
поток выполнения, ограничения, ссылки на исходники и исполняемый фрагмент
с ожидаемой трассой. В README урока есть отдельная ссылка на каждый
демонстрируемый API. Все 41 фрагмент собраны в класс документа компилятором
ASC с оптимизацией и без. Четыре локальных запуска x86-64 (оба движка и
оба режима оптимизации) дали ожидаемые трассы; в каждом JIT-прогоне 44
нативных входа без fallback. Дополнение Markdown сделано после CI, исходники
движка и тестов не изменены.

## 0.2507 — R06 · Общая пространственная математика и интерфейс C89

Числовая основа R06 реализована в
[scene3d_math.cpp](../src/avm2/scene3d_math.cpp) поверх существующих
Matrix3DData и Vector3DData. Преобразует аффинную матрицу в однородную,
составляет преобразования родителя и потомка, вычисляет относительное
преобразование, проецирует с заданным центром камеры и восстанавливает
локальные x/y наклонной плоскости по экранному пикселю. Обратный расчёт
работает при схлопнутой локальной оси Z, отклоняет пересечение в
плоскости глаза и вырожденную проекцию. Неверные и бесконечные входы
не публикуют неверные координаты.

[Интерфейс встраивания C89](../include/flashvm/scene3d.h) предоставляет
[fvm_scene3d_from_affine](../include/flashvm/scene3d.h#L70), [fvm_scene3d_compose](../include/flashvm/scene3d.h#L77), [fvm_scene3d_relative](../include/flashvm/scene3d.h#L87),
[fvm_scene3d_project](../include/flashvm/scene3d.h#L99) и [fvm_scene3d_unproject](../include/flashvm/scene3d.h#L111).
[Реализация](../src/capi/scene3d.cpp) использует общую математику
с проверками указателей, коэффициентов и сохранением выходов при
отказе. Данные принадлежат вызывающему; контекст VM, выделение,
callback и графическое устройство не нужны. Матрицы имеют коэффициенты
binary32, камера хранит double. Это общий C ABI для будущего
подключения сцены; существующее аффинное преобразование 2D сохраняется.

Добавлены [руководство](SCENE3D_MATH.ru.md) /
[EN](SCENE3D_MATH.md) и [урок выбора плоскости](../examples/embedding/scene3d_pick/README.ru.md) /
[EN](../examples/embedding/scene3d_pick/README.md) с двуязычными
построчными комментариями, владением, обработкой ошибок и ожидаемым
выводом. В заголовках геометрии, проекции и AMF3 добавлены русские
пояснения полей и удерживаемого состояния.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_math flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_math|scene3d_api)|flashvm_examples_embedding_scene3d_pick_main)$' -V
```

[Числовой тест](../tests/avm2_scene3d_math.cpp) проверяет 357 наклонных
точек, смешанные иерархии, относительные координаты, однородные матрицы,
вырождения и случаи плоскости глаза. [Тест на C](../tests/scene3d_api.c)
проверяет экспорт C, иерархию, проекции, обратный выбор, совпадение
указателей и отказ без изменения результата. Локально прошли
строгие сборки C90/C++98, ASan/UBSan с выключенной проверкой утечек,
а также связывание с полной headless библиотекой x86-64.
Урок выводит stage 58.333 38.889 и local 25.000 10.000.

R06 остаётся частичным. Реальные z/scaleZ/rotationX/rotationY
DisplayObject, Transform.matrix3D и прикрепляемая перспектива,
спроецированные границы, общие координаты вывода и ввода, маски
и интеграция устройств ещё требуют реализации и проверки.
Поддержка Stage3D пока не заявляется.

Полный локальный выборочный прогон прошли 32 программы C++,
регрессия ABI на C, урок C и 60 запусков SWF из ASC.
Новые экспортированные символы C без искажения имён проверены nm.

[Проверка GitHub Actions 51854127471](https://github.com/bhgv/flashVM/actions/runs/51854127471)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 432 проверок прошли 416, пропущено 16, ошибок нет**.
Оба прогона подтвердили регрессии нативного JIT AVM2.
Тест пространственного ABI C89 и исполняемый урок также прошли на обеих
архитектурах (две отдельные проверки сверх набора из 432). Для пяти функций
созданы отдельные страницы справочника на каждом языке, связанные с
руководством и уроком; синтаксис C89 и относительные ссылки проверены после CI.

## 0.2506 — R04 и R05 · Dictionary AMF3 и ориентации матриц

[Dictionary AMF3](../src/avm2/amf3_dictionary.hpp) добавляет маркер 0x11
для кодировки объектов ByteArray 3 начиная с SWF 10.
[Чтение](../src/avm2/amf3_read_dictionary.inc) и
[запись](../src/avm2/amf3_write_dictionary.inc) сохраняют флаг слабых
ключей, строковые и сериализуемые объектные ключи, циклы и повторные
ссылки. Запись снимает копию живых пар под корнями GC и различает
объекты независимо от изменения индексов сборщиком. Целочисленные
ключи записываются десятичной строкой. При совпадении целого ключа и
строки возникает #2004, сохраняются исходные ByteArray, позиция и словарь.
Другие примитивные ключи, неподдерживаемые классы, AMF0 Dictionary,
SOL и транспорт без версии остаются вне реализации.

[Компоненты Matrix3D](../src/avm2/matrix3d_components.cpp) и их
[типизированная связь с AVM2](../src/avm2/matrix3d_component_values.cpp)
добавляют decompose и recompose с Orientation3D.EULER_ANGLES,
AXIS_ANGLE и QUATERNION. Три Vector3D независимы от исходной матрицы.
Проверены знаковые дробные переносы, неравномерный масштаб,
нечётное отражение по Z, вырождение и восстановление осей.
Аффинная декомпозиция отбрасывает сдвиг и перспективу, при нулевых
масштабах выбирает детерминированный базис. Учтены
[эталонные трассы композиции](https://github.com/ruffle-rs/ruffle/blob/358beabf5a49807bafd0122a73ff62514ceb4b9a/tests/tests/swfs/avm2/matrix3d_compose/output.txt)
и [граничные случаи](https://github.com/ruffle-rs/ruffle/blob/7d0d83720234d77654ed56eaabf0bcc7230bd1a5/tests/tests/swfs/avm2/matrix3d_recompose_edge_cases/output.txt).
Orientation3D включён в существующее ограничение допуска SWF 10.

[Интерполяция](../src/avm2/matrix3d_interpolate.cpp) добавляет
статический interpolate и метод interpolateTo: линейный перенос,
нормализованное кватернионное вращение по короткой дуге, безопасное
совмещение входов и выхода, отказ при некорректном повороте. Исходные
масштабированные базисы влияют на извлечённый поворот. Масштаб и сдвиг
эта реализация не интерполирует.
[Эталон более поздней версии](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/matrix3d_interpolate/output.txt)
использован для числового примера, полного совпадения с Player 10
на всех входах пока нет.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_dictionary_amf flashvm_tests_avm2_matrix3d_components flashvm_tests_avm2_matrix3d_interpolate flashvm_tests_avm2_vector_nested flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(dictionary_amf|matrix3d_components|matrix3d_interpolate)' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as flashVM/examples/actionscript/swf10_*/*.as
```

[Тест AMF](../tests/avm2_dictionary_amf.cpp) сверяет байты, ключи,
усечения, лимиты, слабый/сильный GC, версию и отказы.
[Тест компонент](../tests/avm2_matrix3d_components.cpp) сверяет 27 трасс,
восемь ошибок и числовые обратные преобразования.
[Тест интерполяции](../tests/avm2_matrix3d_interpolate.cpp)
сверяет пять трасс, шесть ошибок и повороты включая короткие дуги.
Оба движка выполняют одинаковые проверки с нативными входами
при наличии JIT. Независимый ASC компилирует настоящий ABC SWF 10
в обоих режимах оптимизации для
[ComponentsMovie](../tests/fixtures/avm2/swf10/ComponentsMovie.as),
[DictionaryMovie](../tests/fixtures/avm2/swf10/DictionaryMovie.as)
и [InterpolationMovie](../tests/fixtures/avm2/swf10/InterpolationMovie.as).

Локально на Linux x86-64 без графического вывода прошла 31 тестовая
программа и 60 запусков ASC (13 тестовых случаев и два урока,
две настройки оптимизации, два движка). Новые исходники компонент, интерполяции и кодека прошли
строгие проверки C++98. Изолированные изменения Dictionary
прошли ASan/UBSan с выключенной проверкой утечек.

### Вложенные типизированные контейнеры

[Связывание типов Vector](../src/avm2/vector_types.cpp) поддерживает два
уровня `Vector.<Vector.<T>>` для int, uint, Number, *, Object и
flash.geom.Vector3D. Два прохода разрешают ссылки TypeName вперёд.
Статический и динамический типы получают один класс и общее полное имя.
Изначально строки равны null. Внешний вектор проверяет точный внутренний
тип и сохраняет ссылки при сборке мусора. При несовместимой строке
возникает #1034, старое значение сохраняется. Статическое использование
и динамическое создание третьего уровня возвращают [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48).
Запись вложенной специализации в AMF3 завершается отказом до публикации
байтов, пока нет поддержки псевдонимов вложенных классов. Граф с обычными
одноуровневыми векторами внутри `Vector.<*>` по-прежнему поддерживается.

[Тест SWF](../tests/avm2_vector_nested.cpp) проверяет по 17 строк и три
ошибки на движок, отказ для SWF 9, идентичность повторных типов, цикл с
общей строкой, перечисление, отказ при лишней глубине и сериализации.
[Фильм ASC](../tests/fixtures/avm2/swf10/NestedVectorMovie.as) охватывает
все шесть базовых типов и проверяет 12 строк с оптимизацией и без неё.
На Linux x86-64 прошли оба движка, каждый вариант дал пять нативных
входов. Под ASan и UBSan с отключённой проверкой утечек прошли
avm2_vector_nested, avm2_vector, avm2_vector_amf и avm2_vector_collections.

### Руководства API и исполняемые уроки

Добавлены двуязычные руководства [геометрия](AVM2_SWF10_GEOMETRY.ru.md) /
[EN](AVM2_SWF10_GEOMETRY.md) и [типизированные контейнеры и AMF3](AVM2_SWF10_CONTAINERS.ru.md) /
[EN](AVM2_SWF10_CONTAINERS.md).
[Урок пространственной проекции](../examples/actionscript/swf10_geometry/README.ru.md) /
[EN](../examples/actionscript/swf10_geometry/README.md) и
[урок общего типизированного графа](../examples/actionscript/swf10_typed_data/README.ru.md) /
[EN](../examples/actionscript/swf10_typed_data/README.md) содержат построчные RU/EN комментарии,
команды компиляции, ссылки API, ожидаемый вывод, владение и ограничения.
Оба урока выполняются ASC harness в обоих движках при двух настройках оптимизации.

R04 и R05 остаются частичными. Произвольные специализации Vector глубже двух уровней,
полная семантика дженериков, прочие ключи Dictionary и варианты AMF,
Matrix3D.pointAt и Utils3D.pointTowards, точное поведение при
бесконечных и вырожденных входах и интеграция сцены R06 ещё открыты.

[Проверка GitHub Actions 51853363389](https://github.com/bhgv/flashVM/actions/runs/51853363389)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 431 проверок прошли 415, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2505 — R05 · Matrix3D, перспектива и однородная проекция

[Matrix3D](../src/avm2/matrix3d.cpp) хранит коэффициенты binary32 по
столбцам, выдаёт независимые rawData и position, определитель,
clone, identity, transpose и invert. При вырождении invert сохраняет
исходную матрицу. Append и prepend поддерживают полное произведение
матриц, перенос, масштаб и вращение с дополнительной точкой поворота.
transformVector, deltaTransformVector и transformVectors используют
одну числовую реализацию для обоих движков.
[Математический слой](../src/avm2/matrix3d_math.cpp) сохраняет
дробные координаты и однородную строку при произведениях 4x4.

Автономная [PerspectiveProjection](../src/avm2/perspective.cpp)
имеет начальный угол обзора 55 градусов на поверхности шириной
500 пикселей, копируемый Point центра и взаимное преобразование
фокусного расстояния и угла. Неверные границы дают #2182 или #2186,
нулевой центр даёт #2007. toMatrix3D возвращает новую матрицу
с глубиной в однородной координате. Центр будет учтён при интеграции
камеры с деревом сцены в R06.

[Utils3D](../src/avm2/utils3d.cpp) реализует projectVector и
projectVectors для типизированных числовых буферов, сохраняет UV,
записывает обратную однородную глубину в T и увеличивает короткие
нефиксированные буферы. Проверяются null, типы и длина фиксированных
буферов.

Воспроизведение с профилем SWF 10 и указанной в 0.2504 ревизией ASC.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_matrix3d flashvm_tests_avm2_utils3d flashvm_tests_avm2_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(matrix3d|utils3d|projection)$' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

[Тесты матриц](../tests/avm2_matrix3d.cpp) сверяют 32 трассы и восемь
ошибок, включая вырождение и вращение вокруг ненулевой точки.
[Тест проекции](../tests/avm2_projection.cpp) сверяет четыре фокусных
расстояния с [независимым эталоном](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/perspective_projection/output.txt),
четыре трассы и шесть ошибок.
[Тест Utils3D](../tests/avm2_utils3d.cpp) сверяет семь трасс и пять
ошибок, включая записанные
[значения проекции](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/utils3d/output.txt).
Все три проверяют допуск SWF 10 и входы в нативный код при наличии JIT.
Собственные программы [Matrix3DMovie](../tests/fixtures/avm2/swf10/Matrix3DMovie.as),
[ProjectionMovie](../tests/fixtures/avm2/swf10/ProjectionMovie.as) и
[Utils3DMovie](../tests/fixtures/avm2/swf10/Utils3DMovie.as)
выполняют настоящий ABC компилятора ASC в обоих режимах.

R05 остаётся частичным: декомпозиция, рекомпозиция, ориентации,
интерполяция и наведение ещё не приняты в этой версии. Интеграция
сцен R06 и обратная проекция при выборе, GPU, оставшиеся API и
полная проверка нечисловых и бесконечных координат не завершены.

Локально на Linux x86-64 без графического вывода прошли 26 тестовых
программ и 36 запусков ASC (девять случаев, два режима оптимизации
и два движка). Новые исходники прошли строгую проверку синтаксиса
C++98 с предупреждениями как ошибками.

[Проверка GitHub Actions 51852015373](https://github.com/bhgv/flashVM/actions/runs/51852015373)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 427 проверок прошли 411, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2504 — R04 и R05 · ASC, слабые ключи Dictionary и Vector3D

[Независимые тесты ASC](../tests/fixtures/avm2/swf10/run_asc_trace.py)
выявили ошибку #1065 при поиске Vector через Multiname с открытым
пространством, AS3 и __AS3__.vec. [Поиск фабрики](../src/avm2/builtin_names.cpp)
теперь распознаёт пакет в наборе пространств до applytype.
Для статического TypeName сохраняется проверка квалифицированной базы.
Удаление числового свойства Vector возвращает успех и оставляет элемент
на месте. Поиск в ссылочном векторе принимает аргумент Object.

[Dictionary](../src/avm2/library_dictionary.cpp) со слабым ключом ранее
удерживал значение и после исчезновения ключа. Теперь после финальной
маркировки [сборщик владельца](../src/gc/common/weak_object.cpp) удаляет
ссылку на значение из закрытой пары. При отсутствии других ссылок
значение освобождается на следующем проходе. Сильная обратная ссылка
из значения на ключ по-прежнему удерживает его.
[Тест](../tests/avm2_dictionary_gc.cpp) охватывает оба движка, оба сборщика,
оба режима строк, восстановление финализатором, повторное использование
ячейки и завершение контекста. Отдельная проверка правки GC воспроизвела
старую ошибку и прошла с ASan/UBSan на Linux x86-64 без проверки утечек.

[Vector3D](../src/avm2/vector3d.cpp) поддерживает x/y/z/w, length,
lengthSquared, три общие оси, clone, toString, скалярное и векторное
произведения, нормализацию, проекцию, угол и расстояние.
[Математические операции](../src/avm2/vector3d_math.cpp) сохраняют
дробные координаты. Асимметрия четвёртой координаты nearEquals повторяет
[записанный вывод Player](https://github.com/ruffle-rs/ruffle/blob/4e689c6c17dbf62273f611a5fa8bb7d3c00650a3/tests/tests/swfs/avm2/vector3d/output.txt#L212-L224).
[Тест SWF](../tests/avm2_vector3d.cpp) сверяет 43 строки и семь ошибок
на движок, GC и отказ SWF 9. `Vector.<Vector3D>` поддерживает null,
точную идентичность класса и проверку присваивания. Для этой новой
специализации остаётся AMF3. Другие классы, все приоритеты пространств
имён и API поздних версий требуют дальнейшей работы. R04 и R05 открыты.

Для воспроизведения нужны профиль player-images ниже, Java и Python 3.
Исходники Ruffle заданной ревизии дают объявления при компиляции.
ВМ загружает только собранные тестовые SWF. Собственные документы
[VectorMovie](../tests/fixtures/avm2/swf10/VectorMovie.as) и
[Vector3DMovie](../tests/fixtures/avm2/swf10/Vector3DMovie.as) дополнены
четырьмя внешними примерами с эталонными трассами. Внешние бинарные
файлы в репозиторий не добавляются.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector3d flashvm_tests_avm2_dictionary_gc flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(vector3d|dictionary_gc)$' -V
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals tests/tests/swfs/avm2/{vector_enumeration,vector_int_access,vector_int_delete,array_vector_null_callback}
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

Локально на Linux x86-64 без графики прошли 23 тестовые программы
и 24 запуска SWF из ASC (шесть примеров, два режима оптимизации, интерпретатор
и нативный JIT). Проверен вывод скомпилированного ABC. Каталог Adobe
playerglobal и аппаратный GPU в эту проверку не входят.

[Проверка GitHub Actions 51850940541](https://github.com/bhgv/flashVM/actions/runs/51850940541)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 424 проверок прошли 408, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2503 — R04 · Обратные вызовы, splice и sort у Vector

[Методы](../src/avm2/vector_callbacks.cpp) map, filter, some, every и
forEach запоминают начальную длину и читают элементы при обходе.
Сборщик мусора видит текущий элемент, индекс, получатель, результат
вызова и создаваемый вектор. Предикаты проверяют строгое логическое
значение. В SWF 10 прямой вызов AS3::map выполняет обработчик и возвращает
undefined. Публичный map создаёт Vector исходной специализации.

[Splice](../src/avm2/vector_splice.cpp) возвращает удалённые элементы
в Vector переменной длины и поддерживает отрицательные смещения и
количество удаляемых элементов. Сохранена особенность SWF 10, позволяющая
изменить длину фиксированного вектора через splice с сохранением fixed.
Приведение после переноса хвоста может вызвать пользовательский код,
поэтому при каждой вставке границы проверяются повторно.
[Sort](../src/avm2/core_calls.inc) использует [сортировку Array](../src/avm2/array_sort.cpp)
для чисел, текста, обратного порядка, проверки уникальности, возврата
индексов и вызова компаратора. Прямой вызов AS3::sort возвращает сам вектор.
Оба движка используют общие обработчики AVM2. Предел версии SWF сохранён.

Поведение сверено с [VectorImpl.as](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as),
[VectorClass-impl.h](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
и [версионными условиями AVMPlus](https://github.com/adobe/avmplus/blob/master/core/AvmCore.cpp#L5950-L5973).
Тесты [обработчиков](../tests/avm2_vector_callbacks.cpp), [splice](../tests/avm2_vector_splice.cpp)
и [сортировки](../tests/avm2_vector_sort.cpp) используют собственный байткод SWF 10.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector_callbacks flashvm_tests_avm2_vector_splice flashvm_tests_avm2_vector_sort
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector_(callbacks|splice|sort)$' -V
```

Локальные прогоны Linux x86-64 прошли в интерпретаторе и нативном JIT.
Проверены 13 фильмов с обработчиками, 16 результатов splice, четыре
ошибки splice, GC, изменение при приведении, передача исключений и
лимиты работы. Нужны отдельные проверки извлечённых методов AS3,
смешанных пространств имён, независимого компилятора, порядка элементов
при равных ключах и других типов Vector. R04 остаётся открытым.

[Проверка GitHub Actions 51850135057](https://github.com/bhgv/flashVM/actions/runs/51850135057)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 422 проверок прошли 406, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2502 — R04 · Приведение, методы, перебор и AMF3 для Vector

[Приведение к тому же типу](../src/avm2/vector_conversion.cpp) сохраняет
объект и fixed. Для другого Vector, Array или индексируемого объекта
движок читает длину один раз и последовательно приводит элементы,
удерживая новый результат переменной длины от сборки мусора. Четыре
формы вызова используют [общий C ABI](../src/avm2/handlers.cpp) в обоих
режимах. При [переборе](../src/avm2/enumeration.cpp) курсор начинается
с единицы, числовые ключи с нуля, а значения читаются в момент обращения.
Уменьшение длины завершает перебор для устаревшего курсора.

К [операциям с началом Vector](../src/avm2/vector_value.cpp) добавились
shift и unshift. [Методы](../src/avm2/vector_methods.cpp) включают reverse,
slice, concat, indexOf, lastIndexOf, join, toString и toLocaleString.
В SWF 10 concat добавляет блоки аргументов в обратном порядке согласно
[историческому поведению AVMPlus](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as).
Join ограничивает рекурсию и сохраняет встроенные нулевые байты.

[Чтение](../src/avm2/amf3_read_vector.inc) и [запись](../src/avm2/amf3_write_vector.inc)
ByteArray AMF3 поддерживают маркеры 0x0d–0x10, числа в сетевом порядке,
fixed, ссылки на строки и объекты, циклы. Маркер объектов различает
звёздочку (*) и Object без имени. Нужен скрипт с известной версией SWF
от 10. Другие псевдонимы классов, AMF0, SOL и транспорт без версии не охвачены.

С профилем player-images ниже запустить тесты [коллекций](../tests/avm2_vector_collections.cpp),
[методов](../tests/avm2_vector_methods.cpp) и [формата AMF3](../tests/avm2_vector_amf.cpp).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector flashvm_tests_avm2_vector_collections flashvm_tests_avm2_vector_methods flashvm_tests_avm2_vector_amf
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector(_collections|_methods|_amf)?$' -V
```

Локальные тесты Linux x86-64 без графики прошли в интерпретаторе и
нативном JIT без fallback. Тесты коллекций и методов проверяют 19 и 28
строк trace, пять и три ошибки на режим, а также лимит работы. Для AMF3
проверены эталонные байты, GC, обрезанные данные, ограничения и отказ
SWF 9. В R04 остаются методы с обратными вызовами, splice, sort, другие
классы элементов, вложенные типы, компилятор и независимые SWF.

[Проверка GitHub Actions 51849342842](https://github.com/bhgv/flashVM/actions/runs/51849342842)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 419 проверок прошли 403, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2501 — R04: пять специализаций Vector и applytype

[Связывание типов Vector](../src/avm2/vector_types.cpp) разрешает встроенную
фабрику `__AS3__.vec::Vector` и статические имена `Vector.<int>`,
`Vector.<uint>`, `Vector.<Number>`, `Vector.<*>`, `Vector.<Object>`.
ABC applytype (0x53) использует общий [обработчик вызова C ABI](../src/avm2/handlers.cpp)
из интерпретатора и нативного JIT. Каждая специализация имеет свой объект
класса и точный ссылочный тип; `Vector.<*>` и `Vector.<Object>` различаются.
Нереализованные параметры класса не подменяются Object.
Связывание и создание встроенных классов ограничены версией SWF 10 и выше.

[Плотное хранилище](../src/avm2/vector_value.cpp) поддерживает конструктор
length/fixed, чтение и запись канонических беззнаковых индексов (включая
добавление на позиции length), аксессоры length/fixed, push и pop.
Числовые элементы первоначально равны нулю, ссылочные — null.
Присваивание использует существующее приведение AS3, push временно удерживает
приведённые значения в корнях до изменения размера.
[Общий обход ссылок GC](../src/gc/common/edges.cpp) учитывает объекты и строки
элементов. Рост ёмкости и копирование учитывают существующие лимиты памяти
и работы. Реализация оригинальная; для проверки значений по умолчанию,
фиксированной длины и pop использована [семантика AVMPlus](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h).

[Исполняемый тест](../tests/avm2_vector.cpp) охватывает пять идентификаторов
класса, 20 значений трассы, типизированный глобальный слот, семь ошибок
исполнения, проверку версии/стека и сборку мусора с живыми объектами/строками.
Сборка и запуск в профиле player-images ниже:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector$' -V
```

Проверка: локальная проверка синтаксиса C++98, в том числе -Wall/-Wextra
для новых модулей, прошла. Дополнительная автономная проверка структуры ABC
теста и статического связывания типов под ASan/UBSan прошла (проверка
утечек локально недоступна).
[Нативный CI 51847526053](https://github.com/bhgv/flashVM/actions/runs/51847526053)
подтвердил три специализированных теста Vector, TypeName и памяти домена и
выбранные регрессии SWF/AVM2/кодеков/worker/каналов/мьютексов на Linux
x86-64 и ARM64: **400 пройдены, 16 пропущены, 0 упали из 416**
на каждой архитектуре. Специализированный тест подтвердил нативный JIT
без fallback. Проверочная ветка содержит идентичные исходники и тесты.
Это подмножество: параметры других авторских/нативных ссылочных классов,
вложенные специализации исполнения, преобразования из других контейнеров,
остальные методы Vector, перебор, сериализация AMF3 Vector и генерация
байткода компилятором ещё открыты. R04 не закрыт.

## 0.2500 — R04: ограниченный разбор ABC TypeName

Парсер ABC 46.16 сохраняет базу и единственный аргумент TypeName, а не
пропускает операнды. Проверяются арность, ненулевая база и оба индекса пула;
нулевой аргумент обозначает тип *. [Проверка графа имён](../src/avm2/generic_names.cpp)
разрешает ссылки вперёд, отклоняет параметризованную базу и выявляет циклы
аргументов за линейное время без рекурсии. Временный массив отметок ограничен
бюджетом памяти ABC. Связывание фильма допускает эти записи начиная с SWF 10;
для SWF 9 возвращается UNSUPPORTED. Разбор TypeName — необходимый шаг, а не
утверждение о доступности Vector при исполнении. Связывание классов, applytype,
типизированные операции Vector и AMF3 остаются открытыми.

[Тест](../tests/avm2_generic_names.cpp) проверяет пять сохранённых ссылок,
восемь ошибочных записей, цепочки из 6000 узлов вперёд и с циклом, лимит памяти,
допуск SWF 9/10 и фактическое исполнение инициализатора с неиспользуемым
пулом TypeName интерпретатором и нативным JIT. Повторить в указанном ниже
профиле: `cmake --build build-r04 --target flashvm_tests_avm2_generic_names`
и `ctest --test-dir build-r04 -R '^flashvm_tests_avm2_generic_names$' -V`.

Проверка: локальные проверки синтаксиса C++98 и дополнительная проверка
графа из 100 000 узлов под ASan/UBSan прошли (проверка утечек локально недоступна).
[Нативный CI 51845733709](https://github.com/bhgv/flashVM/actions/runs/51845733709)
подтвердил специализированные тесты TypeName и памяти домена и выбранные
регрессии SWF/AVM2/кодеков/worker/каналов/мьютексов на Linux x86-64 и ARM64:
**399 пройдены, 16 пропущены, 0 упали из 415** на каждой архитектуре.
Проверочная ветка содержит идентичные исходники среды исполнения и тестов.
[Сборка с зависимостями 51846424941](https://github.com/bhgv/flashVM/actions/runs/51846424941)
также прошла сборку и запуск Linux/Windows/macOS и компиляцию Android ARM64;
это не проверка исполнения TypeName или Vector на этих платформах.

## 0.2499 — R04: проверяемая память домена AVM2

SWF 10 допускает десять ABC-инструкций памяти домена `li8/li16/li32/lf32/lf64`
и `si8/si16/si32/sf32/sf64` с проверкой операндов и существующим общим вызовом
из интерпретатора и JIT через C ABI. [Операции активации](../src/avm2/domain_memory_ops.cpp)
преобразуют операнды до выбора буфера, затем проверяют весь диапазон.
Чтение 8/16 бит беззнаковое, 32 бит — знаковое. Вещественные операции используют
IEEE binary32/binary64. Инструкции работают в little-endian независимо от
ByteArray.endian и не меняют курсор.

[Привязка домена](../src/avm2/domain_memory.cpp) реализует ApplicationDomain.domainMemory
и MIN_DOMAIN_MEMORY_LENGTH (1024) для SWF 10. До назначения ByteArray в домене
используется закрытый нулевой буфер; null освобождает привязку. Домен удерживает
буфер сильной ссылкой, обратные подписки слабые. Изменение размера и замена
данных zlib проверяются до фиксации. Общий ApplicationDomain использует один
буфер в пределах контекста владельца. Общая память ByteArray между контекстами
worker и атомарные операции остаются открытыми.

[Тест памяти домена](../tests/avm2_domain_memory.cpp) охватывает FWS/CWS,
десять инструкций, ошибки границ и типов, знаковость и особые значения IEEE,
независимые и явно общие домены, GC и слабые подписки.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_domain_memory
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_domain_memory$' -V
```

[Нативный CI 51843738081](https://github.com/bhgv/flashVM/actions/runs/51843738081)
подтвердил Linux x86-64 и ARM64 до публикации: 23 значения трассы, FWS/CWS,
20 отказов загрузки, 7 ошибок исполнения на режим и изоляцию доменов,
с нативным JIT без fallback. Регрессии SWF/AVM2/кодеков/worker/каналов/мьютексов
на каждой архитектуре: **398 пройдены, 16 пропущены, 0 упали из 414**.
После сборки соответствующих тестовых программ выборку можно повторить:

```sh
ctest --test-dir build-r04 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_|.*worker.*|.*channel.*|.*mutex.*)' --output-on-failure
```

Временная CI-ветка содержала те же исходники и тесты, что и master `85cceeee`.
[Сборка с зависимостями 51844531928](https://github.com/bhgv/flashVM/actions/runs/51844531928)
также прошла сборку и запуск на Linux, Windows и macOS и компиляцию Android ARM64.
Выполнение новой функции на Windows, macOS и Android пока не подтверждено.
R04 остаётся открытым для Vector, параметризованных типов, Dictionary и
оставшейся семантики AMF3. Полная совместимость SWF 10 или выше не заявляется.

## 0.2498 — R01: переносимость отмены worker

Предыдущая Windows-сборка Bundled dependencies остановилась на
GCC-специфичных операциях `__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` в C worker.
Новый [платформенный флаг](../ports/stop_flag.h) сохраняет acquire/release
для GCC/Clang, использует [interlocked MSVC](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
на Microsoft и не захватывает второй мьютекс при проверке отмены под
мьютексом канала. [Приватная запись worker](../src/capi/worker_state.h)
вынесена из [реализации жизненного цикла](../src/capi/worker_c.c).
Публичный ABI не изменён; интерпретатор и JIT используют существующий
общий механизм кооперативной отмены.

[Тест отмены каналов](../tests/worker_stop_channel.c): 16 повторов
для send/recv ожидающего worker и отмены до старта (64 нативных потока).
Проверяет повторный stop, реальное исключение отмены, неизменность очереди,
снятие регистрации ожидания. Канал не закрывается для пробуждения worker.
[Справочник остановки worker](WORKER_CANCELLATION.ru.md) разделяет
скриптовую обёртку и прямой блокирующий C API.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release, player-images, без StyxRPC: **397 пройдены,
16 пропущены, 0 упали из 413** тестов SWF/AVM2/кодеков/worker/каналов/мьютексов,
включая предыдущий тест знакового расширения в нативном JIT.
Bundled dependencies [51840668567](https://github.com/bhgv/flashVM/actions/runs/51840668567) затем прошёл сборку и запуск desktop Linux, Windows и macOS, а также компиляцию Android ARM64. Это подтверждает сборку/запуск, а не исполнение тестов worker на всех четырёх целях.

## 0.2497 — R03/R04: подсказки рендера и знаковое расширение AVM2

FileAttributes SWF 10 сохраняет UseDirectBlit (0x40) и UseGPU (0x20)
как подсказки по [спецификации SWF v10, с. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
[Чтение документа](../src/swf/document.hpp) отклоняет зарезервированные
биты и эти подсказки у старых контейнеров. [C-запрос метаданных](../src/swf/movieclip_timeline.cpp)
возвращает те же флаги у корня и отдельного клипа после GC.
GPU backend не выбирается и не обещается; программный рендерер работает
по-прежнему.

AVM2 принимает инструкции Player 10 `sxi1` (0x50), `sxi8` (0x51),
`sxi16` (0x52), описанные в [справочнике операций памяти AS3](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
[Декодер](../src/avm2/instruction_decode.cpp) проверяет исходную версию
контейнера в плане, верификатор учитывает один вход и знаковый целочисленный
выход. Пока допуск ограничен профилем SWF 10 и выше; точное разграничение
версий Player и каталогов ещё не выполнено. [Скалярная операция](../src/avm2/scalar.cpp)
маскирует младшие биты и вычисляет знаковый результат определённой
беззнаковой арифметикой. Преобразования примитивов и объектов идут
существующим числовым путём. Оба движка вызывают один C ABI
[`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) из [handlers.cpp](../src/avm2/handlers.cpp);
отдельные реализации инструкций для каждого процессора не нужны.

[Тест](../tests/avm2_swf10_scalar_hints.cpp) проверяет 17 случаев
(границы, отброшенные старшие биты, преобразования примитивов),
все четыре комбинации подсказок, FWS/CWS, оба режима, корень и отдельный
клип после GC. 544 сравнения трасс в 32 запусках инициализатора;
нативный JIT без входов в интерпретатор или fallback.
Девять ошибочных фильмов проверяют старые версии, резервные биты и
нехватку операндов при проверке и транзакционном импорте.

Воспроизведение в сборке player-images (та же конфигурация, что ниже):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, без StyxRPC: **354 пройдены,
16 пропущены, 0 упали из 370** тестов SWF/AVM2/кодеков.
CI Bundled dependencies предыдущей v0.2496: сборки Ubuntu, macOS и Android
arm64 прошли, Windows MSVC остановился на GCC-специфичных атомарных
операциях `worker_c.c` (job 160264903849). Ошибка переносимости остаётся.
Проверка документации всё ещё находит ранее устаревшие ссылки вне этой
серии; несвязанные автоматические изменения не включены.

R03/R04 продолжаются: есть расширение знака, ещё нет domainMemory
load/store, Vector и их компиляторного lowering. Подсказки рендера
не означают аппаратного ускорения. Linux x86-64 JIT проверен локально;
другие архитектуры и эталоны версий Player ещё предстоит проверить.

## 0.2496 — R01/R02: исходная версия ABC-плана и регрессии

[Версия контейнера в плане](../src/avm2/initializer.hpp#L414) фиксируется
[парсером](../src/swf/parser.cpp#L117), переносится в [домен](../src/avm2/domain_resource.cpp#L99)
и сохраняется при [копировании worker](../src/avm2/worker_plans.cpp#L327).
Домен отклоняет неизвестную версию. Это основание для будущих версионных
ограничений классов и API; сами каталоги Player 10.0/10.1 пока не добавлены.
[Тест смешанных версий](../tests/avm2_container_versions.cpp) загружает SWF
9 и 10 в обоих порядках, сравнивает независимые планы после GC и проверяет
статистику JIT. [Тест worker](../tests/avm2_worker_values.cpp) проверяет
исходную версию непосредственно в исполняемом плане рабочего потока;
шесть вариантов в двух версиях и обоих движках, 24 запуска локального
transport. Проверки нативных входов без fallback сохранены.

Расширенная сборка Linux x86-64 Release, player-images, без StyxRPC:
**353 пройдены, 16 пропущены, 0 упали из 369** программ SWF/AVM2/кодеков.
Первый прогон выявил отсутствие правила skip для desktop toolbar без
внешнего SWF/шрифта и устаревшее ожидание запрета дочернего потока
(воспроизводится с библиотекой v0.2494). Тест теперь подтверждает
заглушение только root, доставку PCM дочернего потока и отклонение
повреждённого дочернего блока. Проверка IDE без fixture корректно
пропущена, не считается пройденной.

Команды после конфигурации player-images из R03:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

Для широкого прогона сначала собрать все соответствующие тестовые цели
(или полный проект). 16 пропусков относятся к внешним SWF, инструментам
или отсутствующим возможностям хоста. Полная сборка всех проектов,
физические устройства, другие ABI, каталог API и R03 остаются открытыми.

## 0.2495 — первая часть R03: DefineBitsJPEG4

R01 и R02 остаются в работе; R03 начат. Общий [парсер](../src/swf/parser.cpp)
и [допуск тегов AVM2](../src/swf/avm2_profile.cpp) теперь допускают тег 90
для SWF 10, а [декодер](../src/swf/bitmap.cpp) проверяет восьмибайтовый
заголовок, смещение и единственный точный zlib-поток альфа-канала после
JPEG. Поддержаны встроенные PNG/GIF без отдельного потока альфа.
Ненулевой JPEG DeblockParam отклоняется как неподдерживаемый: сам фильтр
deblocking пока отсутствует. Для PNG/GIF поле не применяется.
AVM1-допуск и остальные новые теги не изменены.

[Новый тест JPEG4](../tests/image_codecs_swf_jpeg4.cpp) проверяет каждый
обрезанный префикс ресурса, версии, лимиты, JPEG/PNG/GIF, альфа-пиксели
текстурной фигуры, FWS/CWS, транзакционную загрузку и входы JIT без fallback.
Linux x86-64 с player-images: JPEG4, JPEG2/3 и PNG/GIF — 3/3 теста прошли.
Не проверены физические устройства, остальные ABI и ненулевой JPEG deblocking.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — первый аудит и допуск версий

База: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Серия | Статус | Доказательства / остаток |
| --- | --- | --- |
| R01 | В работе | Первая сборка Linux x86-64 Release с player-jit выявила устаревшие вызовы декодера фигур в тестах после добавления аргумента версии SWF. Передаётся исходная версия SWF 8, чтобы сохранить тесты зарезервированных битов. Полный baseline, другие ABI и физические устройства ещё требуют проверки. |
| R02 | В работе | SWF 10 с AVM2 допускает прежний проверяемый профиль ABC и тегов без обязательного флага winding в Shape4. Допуск AVM1 сохранён. Будущие версии контейнера отклоняются до распаковки. Версионные каталоги Player 10.0/10.1, ограничения API домена и межверсионные библиотеки остаются открытыми. |
| R03–R25 | Открыты | См. роадмап. Полная совместимость SWF 10, SWF 13, Stage3D и Player 13 не заявляется. |

[Парсер SWF](../src/swf/parser.cpp) разделяет допуск AVM1 и AVM2.
Проверка ABC и тегов сохраняется: одна смена номера заголовка не означает
поддержку новых возможностей. [Тест ABC](../tests/avm2_abc.cpp) проверяет
SWF 9 и 10 в FWS/CWS, отдельный фильм, замену, неверный ABC и лимит
инструкций. [Скалярный тест](../tests/avm2_scalar.cpp) проверяет по 86
значений trace для каждой версии, неверные методы, неподдерживаемые будущие
версии и статистику входов JIT. На Linux x86-64 он прошёл в интерпретаторе
и реальном машинном коде JIT без fallback.
[Тест AVM1](../tests/swf_movieclip_timeline.cpp) подтверждает сохранение
запрета обычного SWF 10 с AVM1.

Воспроизведение из корня репозитория (CMake и Ninja):

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

Все пять выбранных тестов прошли. Дополнительно собраны и успешно
пройдены все 30 изменённых тестовых программ, включая четыре из
первого прогона (31 уникальная программа с учётом AVM1 timeline).
Обнаружены устаревшие якоря документации из предшествующих изменений;
не связанное с этой серией массовое обновление оставлено отдельной задачей. Эта headless-сборка не включает кодеки
изображений, медиа и шрифты; она не заменяет проверку физических устройств/GPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
 -V
```

Приёмка: ожидается полный прогон рабочей ветки.

Это общий нативный компонент для GraphicsPath; объект ActionScript, живые свойства, drawGraphicsData/GraphicsTrianglePath и IGraphicsData остаются открыты. Допуск SWF 13 не включён.

## 0.2529 — R07 · Классы селекторов Graphics и версионные определения

[Нативные классы параметров](AVM2_SWF10_GRAPHICS_OPTIONS.ru.md): GraphicsPathCommand, GraphicsPathWinding, TriangleCulling с SWF 10. Общая таблица параметров использует численные селекторы C ABI пути; константы — собственные фиксированные неперечисляемые члены. Токены поддерживают прямое и рефлективное разрешение имён, неизменяемые константы и вызов существующих мостов drawPath/drawTriangles. Общий допуск по SWF теперь обслуживает и статический ABC, и рефлективное определение классов векторов, геометрии и селекторов Graphics SWF 10.

[Ролик SWF 10](../tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as), [динамические ворота SWF 9](../tests/fixtures/avm2/graphics_options_gate/GraphicsOptionsGateMovie.as), [статические ворота SWF 9](../tests/fixtures/avm2/graphics_options_static_gate/GraphicsOptionsStaticGateMovie.as), [урок AS3](../examples/actionscript/swf10_graphics_options/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_options_admission flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/graphics_options/GraphicsOptionsMovie.as
```

Приёмка: [полный CI](https://github.com/bhgv/flashVM/actions/runs/51896134908), Linux x86-64 и ARM64, на каждой: 11 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform, 452 общих (431 пройден, 21 пропущен), 274 растра/геометрии (273 пройдено, один реальный SWF runner отдельно запущен), 19 C ABI/учебных и две headless minimal проверки. 111 успешных пар интерпретатор/JIT реальных роликов (97 timeline, 6 input, 4 spatial raster, 4 растровых Graphics path/triangles, включая повторные примеры); две пары статического допуска SWF 9 и две пары SWF 13 явно отклонены до trace. Динамический запрет рефлексии SWF 9 и ролик параметров SWF 10 проверены обоими движками и при двух настройках компилятора.

Константа класса CUBIC_CURVE_TO и допуск воспроизведения SWF 13 пока отсутствуют. Типизированные экземпляры этих классов параметров, полная историческая семантика рефлексии/конструктора, объекты GraphicsPath/GraphicsTrianglePath и IGraphicsData, мировая текстурированная геометрия и допуск смешанного Loader остаются открытыми.

## 0.2528 — R07 · Сохраняемый Graphics.drawTriangles

[AS3 drawTriangles](AVM2_GRAPHICS_DRAWTRIANGLES.ru.md) с SWF 10 использует одну таблицу нативных методов и [общий C ABI](FVM_GRAPHICS_CLIP_DRAW_TRIANGLES.ru.md) для обоих режимов и хоста. Типизированные вершины, индексы и UV/UVT проверяются и копируются с учётом лимита работы VM; culling выполняется в локальных координатах, пустые индексы ничего не рисуют, ошибка не публикует часть ввода. Нативная сохраняемая часть удерживает развернутый численный mesh и контур силуэта, живой bitmap, восстанавливает affine mesh устройства без повторного culling и использует общий растр для прямого вывода и записи.

[Реальный ролик SWF 10](../tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as), [ворота рефлексии SWF 9](../tests/fixtures/avm2/graphics_triangles_gate/GraphicsTrianglesGateMovie.as), [пиксельный runner прямого вывода и записи](../tests/avm2_graphics_triangles_render.cpp), [урок AS3](../examples/actionscript/swf10_graphics_triangles/README.ru.md), [урок сохраняемого C89](../examples/embedding/graphics_triangles/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_triangles_render flashvm_examples_embedding_graphics_triangles_main
ctest --test-dir build-r04 -R '^flashvm_examples_embedding_graphics_triangles_main$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_graphics_triangles_render flashVM/tests/fixtures/avm2/graphics_triangles/GraphicsTrianglesMovie.as
```

Приёмка: [полный CI](https://github.com/bhgv/flashVM/actions/runs/51894987673), Linux x86-64 и ARM64, на каждой: 11 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform, 451 общих (431 пройден, 20 пропущено), 274 растра/геометрии (273 пройдено, один реальный SWF runner отдельно запущен), 19 C ABI/учебных и две headless minimal проверки. 103 успешные пары интерпретатор/JIT реальных роликов (89 timeline, включая две повторные пары урока, 6 input, 4 spatial raster, 4 GraphicsPath/Triangles raster); две пары SWF 13 явно отклонены. Реальные пиксели SWF 10 сверены в 10 независимых точках двух видов хоста, прямой/записанный RGBA совпадает после GC; обе настройки компилятора дают пять нативных входов JIT без fallback. Реальный SWF 9 исключает метод. [Короткий gate](https://github.com/bhgv/flashVM/actions/runs/51894696326) также прошёл. C89 урок выводит both 1 1, culled 0 1, preserved 1 в графической и minimal сборках.

Остаются GraphicsPath/GraphicsTrianglePath и IGraphicsData, классы констант, AA, явные UV градиента, мировая перспектива текстурных треугольников, точная семантика покрытия/перекрытия с векторным sink и масками/фильтрами, смешанный Loader и исторический эталон ошибок. Одноцветная перспектива/sink и bitmap/gradient без UV используют контур. Это Graphics display list, не Stage3D; допуск проигрывателя пока SWF 10.

## 0.2527 — R07 · Affine-копия и независимый вывод mesh

[Affine C ABI](FVM_GRAPHICS_MESH_COPY_AFFINE.ru.md) копирует преобразованную геометрию, сохраняя UVT, индексы и исходный порядок оставшихся треугольников; локальный culling не повторяется после отражения. [C-вход независимой записи](FVM_MOVIE_RASTER_MESH.ru.md) владеет mesh и копией текстуры, учитывает их в существующем бюджете записи и использует тот же нативный растр mesh при выводе, включая целый сдвиг начала отсечённой/локальной плитки. Контуры используются только для измерения; прежние ключи кэша только контура и предпросмотр сплошных контуров отключены для mesh.

[Численный и пиксельный тест записи](../tests/avm2_graphics_mesh_record.cpp), [урок affine C89](../examples/embedding/graphics_mesh_transform/README.ru.md), [урок записи C++98](../examples/embedding/graphics_mesh_record/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_record flashvm_examples_embedding_graphics_mesh_transform_main flashvm_examples_embedding_graphics_mesh_record_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_record|flashvm_examples_embedding_graphics_mesh_(transform|record)_main)$' -V
```

Приёмка: [полный CI](https://github.com/bhgv/flashVM/actions/runs/51894173691) прошёл на Linux x86-64 и ARM64: по 11 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform, 450 общих (431 пройден, 19 пропущено), 274 растровых/геометрических (273 пройдено, один реальный SWF runner отдельно запущен), 18 C ABI/учебных проверок. Завершены 95 пар интерпретатор/JIT реальных роликов (83 timeline, 6 input, 4 spatial raster, 2 GraphicsPath); две пары SWF 13 всё ещё явно отклонены. [Отдельный графический и minimal gate](https://github.com/bhgv/flashVM/actions/runs/51893582847) также прошёл. Пример C89 сообщает площадь -16 и выборку 0.25/0.25; C++98 — красный/зелёный после освобождения источников. Нативная запись проверяет равенство прямого/повторного вывода, отражённые UV, UVT, сдвиг отсечения и ошибку приёма.

Эта серия не публикует сохраняемый AS3 mesh или drawTriangles. Нет перспективной мировой проекции mesh, AA, Stage3D, GPU, ключа кэша и точного исторического эталона ошибок. Бюджет копирования проверяется при записи; отсечённый лимит и доступность графики — при выводе. Прежняя семантика очистки/ошибок записи не изменена. Предыдущие открытые работы R06/R07 не завершены.

## 0.2526 — R07 · Эталонный растр треугольников UV/UVT

[C ABI mesh raster](FVM_GRAPHICS_MESH_DRAW.ru.md) применяет проверку по центру пикселя с правилом top-left для обоих направлений обхода и существующие texture sampler и RGBA-композитор. Необязательные нормализованные UV/UVT, повтор, продолжение края, ближайшая и билинейная фильтрация с учётом альфы, поканальные multiply/add. Предварительный ограниченный отсечённый объём работы; публикация активных байтов после полного рисования, сохраняются padding и семантика совпадения буферов.

[Пиксельный тест](../tests/avm2_graphics_mesh_draw.cpp), [урок текстуры C89](../examples/embedding/graphics_mesh_draw/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh_draw flashvm_examples_embedding_graphics_mesh_draw_main
ctest --test-dir build-r04 -R '^(flashvm_tests_avm2_graphics_mesh_draw|flashvm_examples_embedding_graphics_mesh_draw_main)$' -V
```

Приёмка: [GitHub Actions 51892654992](https://github.com/bhgv/flashVM/actions/runs/51892654992) и [графический/minimal этапы 51892363046](https://github.com/bhgv/flashVM/actions/runs/51892363046), Linux x86-64 и ARM64. На каждой архитектуре, player-images: 10 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 449 пакетных SWF/AVM2/worker (430 прошли, 19 явно пропущены, 0 ошибок), 274 теста растра/контуров/масок/viewport (273 прошли, один runner исходных роликов пропущен CTest и выполнен отдельно), 16 проверок C ABI и уроков. 95 пар интерпретатор/JIT (83 timeline, 6 ввод, 4 пространственный растр, 2 растр GraphicsPath); две пары отказа допуска SWF 13, не воспроизведение. Аналитические тесты mesh: два разных обхода с общей диагональю, альфа перекрытия, транзакционный лимит работы, padding, квадранты affine UV, UVT, совпадение текстурных буферов, отсечение отрицательных координат, repeat, фильтрация с учётом альфы, неверный стиль/UV. Урок C89 вывел quad red green blue yellow; budget 31 preserves 16 pixels. Отдельный профиль minimal прошёл проверку валидации без графики и неизменной поверхности. Проверены относительные ссылки и номера строк 12 страниц справочника/уроков. Пропущенные тесты не считаются пройденными.

Это эталонный C ABI устройства, не сохраняемый AS3 drawTriangles и не Stage3D; без проекции world, градиента, обводки, интеграции масок и AA краёв. Без графики после валидации возвращает UNSUPPORTED. Почти вырожденное покрытие и историческое поведение ошибок не сертифицированы. Предыдущие открытые этапы R06 и R07 не закрыты.

## 0.2525 — R07 · Численный mesh треугольников и UVT

[Mesh C ABI](FVM_GRAPHICS_MESH_BUILD.ru.md) копирует ограниченные индексированные или последовательные треугольники с необязательными UV/UVT, проверяет каждый вход до публикации и сохраняет порядок оставшихся исходных треугольников. [Sample C ABI](FVM_GRAPHICS_MESH_SAMPLE.ru.md) проверяет покрытие с границей и вычисляет аффинный UV либо перспективный UVT; [Outline C ABI](FVM_GRAPHICS_MESH_OUTLINE.ru.md) возвращает контуры одинакового обхода для одноцветного nonzero объединения. Функции независимы от контекста и backend, предназначены для общего нативного моста.

[Численный тест](../tests/avm2_graphics_mesh.cpp), [урок C89](../examples/embedding/graphics_mesh/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_mesh
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_mesh$' -V
```

Приёмка: [GitHub Actions 51891623100](https://github.com/bhgv/flashVM/actions/runs/51891623100), Linux x86-64 и ARM64, player-images. На каждой архитектуре: 9 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 448 пакетных SWF/AVM2/worker (429 прошли, 19 явно пропущены, 0 ошибок), 274 теста растра/контуров/масок/viewport (273 прошли, один runner исходных роликов пропущен CTest и выполнен отдельно), 15 проверок C ABI и уроков. 95 пар интерпретатор/JIT (83 timeline, 6 ввод, 4 пространственный растр, 2 растр GraphicsPath); две пары отказа допуска SWF 13, не воспроизведение. Каждый пиксельный JIT-прогон GraphicsPath дал 6 нативных входов. Численный эталон mesh проверил 338 точек обоих обходов; урок C89 вывел triangles 2, second area -100, uvt 0.190476 0.571429 2.100000, union 1 1, culled 1. Проверены относительные ссылки и номера строк 10 изменённых страниц справочника/уроков. Пропущенные тесты не считаются пройденными.

Эта серия не открывает AS3 drawTriangles, GraphicsTrianglePath, IGraphicsData или растеризацию текстур. Положительный T, точные размеры, диапазоны координат и вырожденность — политика численной безопасности; историческое поведение ошибочных потоков и точные предикаты почти вырожденных фигур остаются открытыми. Перспективные обводки/bitmap/gradient/text из R06, Stage3D и предыдущие незакрытые этапы не завершены.

## 0.2524 — R07 · Типизированный GraphicsPath и winding

[Численный C ABI](FVM_GRAPHICS_PATH_BUILD.ru.md), [сохраняемый C ABI](FVM_GRAPHICS_CLIP_DRAW_PATH.ru.md), [метод AS3 и рефлексия](AVM2_GRAPHICS_DRAWPATH.ru.md). Декодирование и копирование типизированных путей через существующее сохраняемое перо, единая таблица вызова и рефлексии, сохранение курсора при некорректном входе. SWF 10 drawPath использует evenOdd либо nonZero; кубический селектор и перо SWF 13 имеют общий C ABI, но реальное воспроизведение SWF 13 пока за пределом допуска.

[Численный тест](../tests/avm2_graphics_path.cpp), [пиксельный тест](../tests/avm2_graphics_path_render.cpp), [урок AS3](../examples/actionscript/swf10_graphics_path/README.ru.md), [урок C89](../examples/embedding/graphics_path/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_graphics_path flashvm_tests_avm2_graphics_path_render
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_graphics_path$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render flashVM/tests/fixtures/avm2/graphics_path/GraphicsPathMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_graphics_path_render --expect-unsupported --swf-version 13 \
  flashVM/tests/fixtures/avm2/graphics_path_cubic/GraphicsPathCubicMovie.as
```

Приёмка: [GitHub Actions 51890691755](https://github.com/bhgv/flashVM/actions/runs/51890691755), Linux x86-64 и ARM64, player-images. На каждой архитектуре: 8 ранних численных/C ABI, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 447 пакетных SWF/AVM2/worker (428 прошли, 19 явно пропущены, 0 ошибок), 274 теста растра/контуров/масок/viewport (273 прошли, один runner исходных роликов пропущен CTest и выполнен отдельно), 14 проверок C ABI и уроков. 95 пар интерпретатор/JIT (83 timeline, 6 ввод, 4 пространственный растр, 2 растр GraphicsPath); два независимых варианта сборки реального SWF 13 отклонены в обоих режимах с UNSUPPORTED, не воспроизведены. Каждый пиксельный JIT-прогон GraphicsPath дал 6 нативных входов без fallback. 12 аналитических пиксельных точек для двух преобразований устройства, полное совпадение RGBA прямого и независимого растра после GC. Урок C89 проверил commands 10, evenOdd 1 0, nonZero 1 1, preserved 1, cubic 1 0 1 0. Проверены 12 страниц справочника и уроков, ссылки на исходники и исторический хвост. Пропущенные тесты не считаются пройденными.

Раздельные сохраняемые части между вызовами, класс-токены GraphicsPathCommand/GraphicsPathWinding, объекты GraphicsPath и IGraphicsData, drawGraphicsData, drawTriangles, UVT, смешанный Loader и исторический эталон ошибок остаются открытыми. Перспективные обводки/bitmap/gradient/text из R06 и Stage3D не завершены. Тест SWF 13 проверяет отказ допуска до R11; это не воспроизведение.

## 0.2523 — R06 · Реальный перспективный растр одноцветной заливки

[C ABI проекции в устройство](FVM_SCENE3D_PROJECT_FILL_PATH_DEVICE.ru.md) переносит affine хоста в однородные числители до деления. [Рендеринг](AVM2_SPATIAL_RENDER.ru.md) получает world/camera один раз на узел и использует тот же числовой контур для прямого растра, detached recording, геометрической маски, scrollRect и фона. Плоские цепочки сохраняют прежний путь; preview-кэш affine не применяется к пространственной заливке.

[Пиксельный тест](../tests/avm2_scene3d_render.cpp), [SWF10 fixture](../tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_render/README.ru.md), [урок C89](../examples/embedding/scene3d_path_device/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_render
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_render flashVM/tests/fixtures/avm2/spatial_render/SpatialRenderMovie.as
```

Приёмка [GitHub Actions 51888932145](https://github.com/bhgv/flashVM/actions/runs/51888932145), Linux x86-64 и ARM64, player-images. На каждой архитектуре: 7 ранних геометрических, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 445 пакетных SWF/AVM2/worker (427 прошли, 18 явно пропущены с кодом 77, 0 ошибок), 272 теста растра/контуров/масок/viewport и 13 тестов C ABI и уроков. 89 пар интерпретатор/JIT (79 timeline, 6 ввод, 4 растр); 14 нативных входов при каждом JIT-прогоне растра без fallback. В 14 контрольных точках для двух viewport хоста оба пути растра совпали полностью по RGBA; проверены наклон, кривая, near-пересечение, скрытая плоскость, маска, scrollRect, фон и 2D-сосед. Урок C89 сверил 6 вершин, границы 10.000 8.000 13.000 14.000 и попадание 1. Проверены 26 страниц справочника и уроков, история и команды. Пропущенные тесты не считаются пройденными.

Не завершены перспективные обводки, текстуры, градиенты, текст, BitmapData.draw, пространственная Scale9, drag, специальные состояния кнопок, смешанный Loader и Stage3D/AGAL. API захвата путей без размеров поверхности пока возвращает UNSUPPORTED для пространственного узла.

## 0.2522 — R06 · Перспективная геометрия заливок

[C ABI](FVM_SCENE3D_PROJECT_FILL_PATH.ru.md) принимает локальный путь с линиями, квадратичными и кубическими кривыми, отсекает до перспективного деления и возвращает независимый путь сцены. Адаптивное разбиение де Кастельжо ограничено по точности и объёму работы. Правило заливки остаётся у вызывающего; ошибки не изменяют исходный путь и слот результата.

[Регрессия](../tests/avm2_scene3d_path.cpp), [урок C89](../examples/embedding/scene3d_path/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_path
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_path$' -V
```

Приёмка [GitHub Actions 51887535883](https://github.com/bhgv/flashVM/actions/runs/51887535883): Linux x86-64 и ARM64, профиль player-images. На каждой архитектуре независимые числовые проверки 851 точки прямоугольника и 2004 выборок двух кривых при отражении, плюс отсечение кривых за глазом, правила заливки, бюджет и атомарность ошибок. 7 ранних геометрических, 43 целевых AVM2, 6 старых Transform/цвет/C тестов, 444 пакетных SWF/AVM2/worker (427 прошли, 17 пропущены с кодом 77, 0 ошибок), 272 теста растра/контуров/масок/viewport, 12 тестов C ABI и уроков. 85 пар интерпретатор/JIT (79 timeline, 6 ввод); проверены числовые трассы 13 и 1444 строк и 6 страниц документации. Урок проверил 6 вершин, границы 1.500 -1.000 3.000 1.000 и попадание 1.

Это числовая геометрия заливок, пока без подключённого перспективного вывода display list, текстур, обводок и Stage3D.

## 0.2521 — R06 · Реальный пространственный ввод AVM2

[C ABI собственных контуров](FVM_SCENE3D_CLIP_HIT_OWN_SHAPE.ru.md) и [локальной точки](FVM_SCENE3D_CLIP_STAGE_TO_LOCAL.ru.md) переиспользуют общие числовые и геометрические операции. [Выбор цели AS3](AVM2_SPATIAL_INPUT.ru.md) проверяет пространственные контуры, маски, viewport предка и hitArea в порядке отрисовки. MouseEvent.localX/Y и SWF10+ mouseX/Y учитывают камеру, getObjectsUnderPoint использует ту же геометрию. Плоские цепочки, старые свойства SWF9 и путь AVM1 сохранены. Для плоского ввода также исправлен допуск потомка через viewport предка без соседней маски.

[Нативная регрессия](../tests/avm2_scene3d_hit.cpp), [runner реального ввода](../tests/avm2_scene3d_input.cpp), [SWF10 AS3](../tests/fixtures/avm2/spatial_input/SpatialInputMovie.as), [SWF9 AS3](../tests/fixtures/avm2/spatial_input/FlatInputMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_input/README.ru.md), [урок C89](../examples/embedding/scene3d_input/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_scene3d_input
ctest --test-dir build-r04 -V -R '^flashvm_tests_avm2_scene3d_hit$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_scene3d_input flashVM/tests/fixtures/avm2/spatial_input/SpatialInputMovie.as \
  flashVM/examples/actionscript/swf10_spatial_input/SpatialInputTutorial.as
```

Приёмка [GitHub Actions 51887049257](https://github.com/bhgv/flashVM/actions/runs/51887049257), Linux x86-64 и ARM64, профиль player-images: на каждой архитектуре 6 ранних геометрических, 42 целевых AVM2, 6 старых Transform/цвет/C тестов, 443 пакетных SWF/AVM2/worker (426 прошли, 17 пропущены с кодом 77, 0 ошибок), 271 тест растра/контуров/масок/viewport и 11 тестов C ABI/уроков. 79 пар интерпретатор/JIT для timeline и 6 пар реального ввода SWF10/SWF9 и урока (оба варианта ASC); JIT входил в нативный код 25–28 раз в каждом тесте ввода без интерпретаторного fallback. Независимые числовые трассы displayobject_z (13 строк) и perspective_projection (1444 строки) совпали с допуском 1e-6. Проверены 26 изменённых страниц справочника и уроков, история и команды. Пропущенные внешние fixtures не считаются пройденными.

Перспективный вывод, пространственный drag, специальные состояния кнопок, точные попадания bitmap/text, Scale9, экранные обводки и смешанные версии Loader ещё не завершены. Проверка проводилась нативными событиями хоста, а не физическим устройством.

## 0.2520 — R06 · Однородное отсечение прямоугольника

[Числовой C ABI](FVM_SCENE3D_CLIP_RECT.ru.md) отсекает прямоугольник локальной плоскости z=0 до деления по положительной глубине W+Z/focal и четырём краям сцены. Возвращает до девяти вершин с local_x/y, stage_x/y и depth. Сохраняет локальный обход, допускает вырожденную геометрию, пустую область и не использует выделения или контекст. При численно ненадёжной проекции выход неизменен. Это подготовка общего API для вывода, а не изменение обычных точечных запросов или растра.

[Нативная регрессия](../tests/avm2_scene3d_clip_rect.cpp), [урок C89](../examples/embedding/scene3d_clip_rect/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_clip_rect
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_clip_rect$' -V
```

**Приёмка:** [GitHub Actions 51885077919](https://github.com/bhgv/flashVM/actions/runs/51885077919) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 6 ранних числовых проверок/C ABI, 42 целевых теста AVM2/3D, 6 регрессий прежнего Transform/C, 442 общих теста AVM2/SWF/worker/channel/mutex (426 прошли, 16 пропущены профилем, 0 ошибок), 271 тест формы/контуров/масок/областей показа/обводок/растра (все прошли) и 10 проверок C API и уроков встраивания. Новый нативный тест отсечения проверяет 2491 точку независимой сетки принадлежности, максимальный многоугольник из девяти вершин, пересечения глаза/viewport, вырожденный/пустой результат и атомарность проверки ошибок. Урок C89 вывел шесть вершин и границы сцены (1.500, -1.000, 3.000, 1.000). Все 79 пар интерпретатор/JIT прошли, во всех запусках JIT были нативные входы. Оригинальные Copy2D/Copy3D 13 строк и полный perspective_projection 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Относительные ссылки и якоря строк проверены в 8 изменённых страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

API пока не включён в отрисовку, произвольные target-границы, маски или реальный ввод. Порог глаза выбирает вызывающая сторона; соответствие границы Adobe Player не подтверждено.

## 0.2519 — R06 · Пространственные границы сцены

[Общий C ABI](FVM_SCENE3D_CLIP_STAGE_BOUNDS.ru.md) независимо проецирует локальные прямоугольники клипа и каждого пространственного потомка. [Прямые числовые границы](FVM_SCENE3D_PROJECT_BOUNDS.ru.md) допускают видимую плоскость с ребра. Для SWF10+ [getBounds(stage), getRect(stage), hitTestPoint(false) и hitTestObject](AVM2_DISPLAYOBJECT_SPATIAL_BOUNDS.ru.md) используют общую реализацию для хоста, интерпретатора и JIT. Плоские цепочки, SWF9 и AVM1 сохраняют прежний путь. Пустая/скрытая область даёт нули, пересечение глаза — отказ, выходы C API сохраняются при отказе.

[Нативная регрессия](../tests/avm2_scene3d_bounds.cpp), [AS3 тест](../tests/fixtures/avm2/swf10/SpatialBoundsMovie.as), [урок C89](../examples/embedding/scene3d_bounds/README.ru.md), [урок AS3](../examples/actionscript/swf10_spatial_bounds/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_bounds flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_bounds$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBoundsMovie.as \
  flashVM/examples/actionscript/swf10_spatial_bounds/SpatialBoundsTutorial.as
```

**Приёмка:** [GitHub Actions 51884270588](https://github.com/bhgv/flashVM/actions/runs/51884270588) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 5 ранних числовых проверок/C ABI, 41 целевой тест AVM2/3D, 6 регрессий прежнего Transform/C, 441 общий тест AVM2/SWF/worker/channel/mutex (425 прошли, 16 пропущены профилем, 0 ошибок), 271 тест формы/контуров/масок/областей показа/обводок/растра (все прошли) и 9 проверок C API и уроков встраивания. 79 пар интерпретатор/JIT, во всех запусках JIT были нативные входы. Оригинальные Copy2D/Copy3D 13 строк и полный perspective_projection 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Новый урок C89 вывел края проекции (160.000, 210.000, 210.000, 260.000), 2D (220.000, 270.000, 320.000, 370.000). Относительные ссылки и якоря строк проверены в 28 изменённых страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Локальные прямоугольники кривых и обводок дают консервативное приближение, не точную границу растра. Произвольные target-координаты, отсечение глаза/viewport, Scale9, экранные толщины обводок, маски для точных видимых границ, растеризация и ввод остаются открытыми.

## 0.2518 — R06 · Пространственное попадание в форму

[hitTestPoint(x,y,true)](AVM2_DISPLAYOBJECT_SPATIAL_HIT.ru.md) для SWF 10+ вызывает [общий C ABI](FVM_SCENE3D_CLIP_HIT_SHAPE.ru.md). Каждый пространственный узел проверяется в собственной локальной плоскости; прежний 2D-путь, SWF9 и AVM1 сохранены. Заливки, обычные обводки положительной толщины, проверки масок и scrollRect используют одну проекцию. Скрытая плоскость не исключает независимо преобразованных потомков. При отказе C API сохраняет выход. Сложные функции общие для интерпретатора, JIT и хоста.

[Нативная регрессия](../tests/avm2_scene3d_hit.cpp), [AS3-тест](../tests/fixtures/avm2/swf10/SpatialShapeMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_hit/README.ru.md), [урок C89](../examples/embedding/scene3d_hit/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_hit flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_hit$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialShapeMovie.as \
  flashVM/examples/actionscript/swf10_spatial_hit/SpatialHitTutorial.as
```

**Приёмка:** [GitHub Actions 51883052663](https://github.com/bhgv/flashVM/actions/runs/51883052663) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 4 ранних числовых проверки/C ABI, 40 целевых тестов AVM2/3D, 6 регрессий прежнего Transform/C, 440 общих тестов AVM2/SWF/worker/channel/mutex (424 прошли, 16 пропущены профилем, 0 ошибок), 271 тест формы/контуров/масок/областей показа/обводок/растра (все прошли) и 8 проверок C API и уроков встраивания. 74 компиляции ASC и 75 пар интерпретатор/JIT, во всех запусках JIT были нативные входы. Оригинальные Copy2D/Copy3D 13 строк и полный perspective_projection 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Ссылки и якоря проверены в 22 страницах справки/уроков; исправлены старые якоря строк блоков кадров, инициализаторов, управления сценой и обводок. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Hairline, pixelHinting и необычная обводка пока используют прежнюю affine-проверку. shapeFlag=false, hitTestObject, пространственная Scale9, границы объектов, растр, специальные проверки текста/битмапов и реальный ввод не закончены. Набор аналитических трасс не подтверждает полную совместимость Player.

## 0.2517 — R06 · Подготовленная проекция плоскости и границы

Четыре новых C89-вызова [подготовленной плоскости](FVM_SCENE3D_PLANE_PREPARE.ru.md) переиспользуют числовой слой проекции: подготовка, прямой и обратный расчёт точки, границы целиком видимого прямоугольника. Матрица и камера не удерживаются; четыре строки double независимы от источников, а W и Z/focal вычисляются раздельно для проверки близости глаза. Сжатая ось Z допустима; плоскость через глаз отклоняется. Все выходы сохраняются при отказе. Старый API точки xyz и его порядок вычислений не изменены.

[Нативная регрессия](../tests/avm2_scene3d_plane.cpp), [урок C89](../examples/embedding/scene3d_plane/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_plane flashvm_tests_avm2_scene3d_math
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_(plane|math)$' -V
```

**Приёмка:** [GitHub Actions 51881472636](https://github.com/bhgv/flashVM/actions/runs/51881472636) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 3 ранних числовых проверки/C ABI, 39 целевых тестов AVM2/3D, 6 регрессий прежнего Transform/C, 439 общих тестов AVM2/SWF/worker/channel/mutex (423 прошли, 16 пропущены профилем, 0 ошибок), 7 проверок C API и уроков встраивания. Новый урок C вывел границы (160.000, 204.545, 200.000, 235.000), точку сцены (176.923, 217.308) и локальную (40.000, 20.000). 70 компиляций ASC, 71 пара интерпретатор/JIT с ненулевым числом нативных входов в каждом запуске JIT. Оригинальные Copy2D/Copy3D 13 строк и полный perspective_projection 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Ссылки и якоря строк проверены в 16 страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Это числовые границы прямоугольника, а не произвольного объекта или поддерева. Отсечение многоугольником, raster, маски, фактическое попадание и ввод не реализованы этой серией.

## 0.2516 — R06 · Пространственные запросы координат

[Снимок проекции C ABI](FVM_SCENE3D_CLIP_PROJECTION_STATE.ru.md) читает мировую матрицу и ближайшую камеру в том же обходе живого дерева, сохраняя смещения scrollRect. Проверка поз без callback оставляет точный исходный double affine-путь для полностью плоской цепочки. [DisplayObject.localToGlobal/globalToLocal](AVM2_DISPLAYOBJECT_SPATIAL_POINTS.ru.md) используют общую проекцию и обратный луч в SWF 10; новые local3DToGlobal/globalToLocal3D проверяют версию при прямом, динамическом вызове и привязке функции. Запрос не меняет позу и камеру. Отказ числовой проекции или пересечения даёт NaN x/y.

[Нативная регрессия](../tests/avm2_scene3d_points.cpp), [AS3-тест](../tests/fixtures/avm2/swf10/SpatialPointMovie.as), [проверка SWF9](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_points/README.ru.md), [урок C89](../examples/embedding/scene3d_points/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_points flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_points$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialPointMovie.as \
  flashVM/examples/actionscript/swf10_spatial_points/SpatialPointTutorial.as
```

**Приёмка:** [GitHub Actions 51880479794](https://github.com/bhgv/flashVM/actions/runs/51880479794) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 38 целевых тестов AVM2/3D, 6 регрессий прежнего Transform/C, 438 общих тестов AVM2/SWF/worker/channel/mutex (422 прошли, 16 пропущены профилем, 0 ошибок), 6 проверок C API и уроков встраивания. 70 независимых компиляций ASC (с оптимизацией и без), 71 пара интерпретатор/JIT с ненулевым числом нативных входов в каждом запуске JIT. Оригинальные Copy2D и Copy3D: 13 строк трассы; полный `perspective_projection`: 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Относительные ссылки и якоря строк проверены в 38 изменённых страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Проекция проверяется аналитическими значениями и обратным проходом, а не оригинальной числовой трассой Flash для произвольных 3D-запросов. Камера отдельных цепочек и неопределённые пересечения пока предварительные. Растр, пространственные границы, hit testing, маски и ввод мыши/drag ещё не закончены.

## 0.2515 — R06 · Атомарное копирование пространственного Transform

[DisplayObject.transform](AVM2_DISPLAYOBJECT_TRANSFORM.ru.md) с SWF 10 использует новый [C API копирования](FVM_SCENE3D_CLIP_COPY_TRANSFORM.ru.md), общий для интерпретатора и JIT. Сохраняет прежний SWF 9/AVM1 путь. Матрица (включая состояние знаковых масштабов и углов), affine и локальный цвет копируются в независимую цель; 2D-источник удаляет прежнюю 3D-позу. Дети, родитель и локальная камера цели не меняются. Самоприсваивание не меняет живую Matrix3D. Общая транзакция восстанавливает обе карты при отказе выделения; старую обратную ссылку отвязывает только успешная последняя публикация позы. Геттеры источника могут запускать скрипт до транзакции; явные побочные эффекты сохраняются.

[Нативная регрессия](../tests/avm2_scene3d_copy.cpp) проверяет обе транзакции с инъекцией отказов, GC, независимость, чужой контекст и исключение геттера. [AS3 SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as), [общий 2D-ролик SWF 9/10](../tests/fixtures/avm2/swf9_spatial_gate/FlatTransformCopyMovie.as), [урок AS3](../examples/actionscript/swf10_spatial_copy/README.ru.md), [урок C89](../examples/embedding/scene3d_copy/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_copy flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_copy$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformCopyMovie.as \
  flashVM/examples/actionscript/swf10_spatial_copy/SpatialCopyTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_transform_copy_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

**Приёмка:** [GitHub Actions 51878674863](https://github.com/bhgv/flashVM/actions/runs/51878674863) прошёл на Linux x86-64 и ARM64, профиль `player-images`. На **каждой** архитектуре: 37 целевых тестов AVM2/3D, 6 регрессий прежнего Transform/C, 437 общих тестов AVM2/SWF/worker/channel/mutex (421 прошёл, 16 пропущены профилем, 0 ошибок), 5 проверок C API и уроков встраивания. 66 независимых компиляций ASC (с оптимизацией и без), 67 пар интерпретатор/JIT с ненулевым числом нативных входов в каждом запуске JIT. Оригинальные Copy2D и Copy3D из `geom_transform`: 13 строк трассы; полный `perspective_projection`: 1444 строки, обе настройки ASC и оба движка, допуск конечных чисел 1e-6. Относительные ссылки и якоря строк проверены в 24 изменённых страницах справки/уроков. Аппаратный вывод и другие профили этим прогоном не сертифицированы.

Независимый эталон Copy2D/Copy3D подтверждает числовое копирование матрицы, **не весь geom_transform**. Сохранение камеры назначения — выбранная политика до дополнительных сведений о Flash. Проекция точки, обратное преобразование, спроецированный вывод, границы, маски, попадания и Stage3D остаются открыты.

## 0.2514 — R06 · Привязка перспективной камеры

[Transform.perspectiveProjection](AVM2_TRANSFORM_PERSPECTIVEPROJECTION.ru.md) использует пять новых функций C89 в обоих движках. Заданные параметры копируются, чтения возвращают отдельные живые обёртки одной цели. У Stage и корня отдельные неявные камеры; у обычного клипа без локального назначения null. Удаление не создаёт камеру через старую обёртку; новая камера видна через неё. Присваивание не переводит affine в 3D. Выходы C API хранятся у вызывающего; атомарная публикация и GC проверяются с инъекцией отказа выделения. Исправлена проверка нативного Stage в общем Transform. Сложное вычисление угла/фокуса и поиск ближайшей камеры выполняются в C API, а не дублируются в JIT.

[Нативный тест](../tests/avm2_scene3d_projection.cpp), [ролик](../tests/fixtures/avm2/swf10/AttachedProjectionMovie.as), [урок AS3](../examples/actionscript/swf10_attached_projection/README.ru.md), [урок C89](../examples/embedding/scene3d_projection/README.ru.md).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_projection$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/AttachedProjectionMovie.as \
  flashVM/examples/actionscript/swf10_attached_projection/ProjectionTutorial.as
python3 flashVM/tests/fixtures/avm2/swf10/run_perspective_projection_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
```

Приёмка: [GitHub Actions 51876279928](https://github.com/bhgv/flashVM/actions/runs/51876279928), Linux x86-64 и ARM64, **на каждой архитектуре**: 36 целевых нативных тестов; общий набор 420 прошли, 16 пропущены, 0 отказов из 436 (прежние ограничения профиля); 56 явно отмеченных компиляций ASC и 57 пар интерпретатор/нативный JIT (включая нативный smoke-тест таймлайна). JIT выполнял машинный код без неожиданных fallback. Полный неизменённый исходник Ruffle `perspective_projection` и эталон из 1444 строк ревизии `02ba23c03a2c777d05ccc74af0cd5d733a23aebd` совпали в двух режимах оптимизации ASC и двух движках на обеих архитектурах. Отдельно включаемый компаратор сохраняет количество строк, нечисловой текст и пунктуацию точно; конечные числа сравниваются с относительным/абсолютным допуском 1e-6. Все четыре проверки C89 ABI/учебников прошли; проверены относительные пути и номера строк в 33 изменённых справках/учебниках. Дополнительный прогон прежнего Transform: [GitHub Actions 51876792170](https://github.com/bhgv/flashVM/actions/runs/51876792170) — шесть тестов на каждой архитектуре (матрица/цвет, откат выделений и прежний C ABI).

Открыты точные крайние случаи Flash при resize/noScale и неконечных аргументах; конечная валидация также применяется к автономным камерам. Не заявляется полная совместимость Flash. Не выполнены полное копирование Transform, преобразование точки с перспективой, спроецированный вывод, границы, маски, попадания и Stage3D.

## 0.2513 — R06 · Двусторонние пространственные масштабы и повороты

[Скаляры DisplayObject](AVM2_DISPLAYOBJECT_SPATIAL_BASIS.ru.md)
используют C89 ABI [чтения масштаба](FVM_SCENE3D_CLIP_GET_SCALE.ru.md),
[записи масштаба](FVM_SCENE3D_CLIP_SET_SCALE.ru.md),
[чтения угла](FVM_SCENE3D_CLIP_GET_ROTATION.ru.md) и
[записи угла](FVM_SCENE3D_CLIP_SET_ROTATION.ru.md) в обоих движках.
В SWF 10 доступны фиксированные неперечисляемые scaleZ/rotationX/Y/Z;
вызывающий SWF 9 их не видит. RotationZ — псевдоним rotation в прежнем
2D-пути; scaleZ и rotationX/Y переводят локальную affine в 3D при записи.
Ресурс живой матрицы хранит заданные скаляры, знаки масштабов, сдвиг осей
и направления вырожденных столбцов. Поворот Rz*Ry*Rx в градусах.
Внешняя правка линейных коэффициентов сбрасывает состояние, правка
только переноса сохраняет. Контракт числового Matrix3D.decompose не изменён.
Общие проверка конечности, атомарная публикация affine/позы и GC.

[Нативная регрессия](../tests/avm2_scene3d_translation.cpp) проверяет
значения масштабов/углов по умолчанию, перевод, отрицательные и нулевые
масштабы, нормирование углов, совпадение осей, сдвиг, однородную строку,
отказы выделения и GC. [SWF-тест](../tests/fixtures/avm2/swf10/SpatialBasisMovie.as),
[урок AS3](../examples/actionscript/swf10_spatial_basis/README.ru.md)
и [урок C89](../examples/embedding/scene3d_clip/README.ru.md) показывают
тот же контракт. Повторить в профиле player-images:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialBasisMovie.as \
  flashVM/examples/actionscript/swf10_spatial_basis/SpatialBasisTutorial.as
```

Приёмка: [GitHub Actions 51873680510](https://github.com/bhgv/flashVM/actions/runs/51873680510)
на Linux x86-64 и ARM64, профиль player-images. На каждой архитектуре:
35 целевых тестов прошли (входят в широкий пакет); 419 прошли, 16 штатно
пропущены, 0 ошибок из 435 регрессий. 50 обозначенных компиляций ASC и
51 пара исполнений интерпретатор/JIT (включая обе оболочки независимого
числового эталона displayobject_z). SWF-тест базиса имел 18 нативных входов,
урок — три, с обеими настройками ASC на обеих архитектурах. Три проверки
C89 геометрии/API/уроков прошли, включая восстановление масштаба со знаком
после поворота. Проверены относительные пути и номера строк в 38 изменённых
страницах справочников и уроков. Нативный запуск Windows и Android в этой
серии не проверялся.

Остаётся проверить точное внешнее поведение Flash при произвольных знаках,
переводе при значениях по умолчанию, сдвиге, вырожденных матрицах и совпадении
осей. Назначение всего Transform, камера, перспективная растеризация,
границы, маски, ввод и семантика Stage/Loader открыты.
Исходный графический сценарий displayobject_z всё ещё не принят.
R06 открыт: реализованы числовые скаляры, а не полная поддержка Player 10/13.

## 0.2512 — R06 · Двусторонний перенос DisplayObject

[DisplayObject.x/y/z](AVM2_DISPLAYOBJECT_Z.ru.md) использует общие операции C89
[чтения](FVM_SCENE3D_CLIP_GET_TRANSLATION.ru.md) и
[записи](FVM_SCENE3D_CLIP_SET_TRANSLATION.ru.md). Чтение Z без позы возвращает
ноль без перехода; запись Z, даже нуля, переводит текущую affine в 3D.
Пространственная запись сохраняет остальные коэффициенты и живую привязку.
Для X/Y без позы используется прежний путь. Интерпретатор и JIT используют
единый барьер публикации. Преобразование в Number выполняется до выбора
текущей привязки; отказ пространственной записи сохраняет прежнюю позу.
В SWF 9 новый фиксированный член z недоступен. Stage отклоняет запись z.

[Нативная регрессия](../tests/avm2_scene3d_translation.cpp) охватывает переход,
атомарность отказов выделения, GC, идентичность матрицы и чтение координат.
[SWF-тест](../tests/fixtures/avm2/swf10/SpatialTranslationMovie.as),
[урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md) и
[урок C89](../examples/embedding/scene3d_clip/README.ru.md) показывают
скалярный и матричный пути. Тест SWF 9 проверяет динамическую видимость
и рефлексию. Версия вызывающего передаётся также при поиске через with;
прежние тесты кнопок явно выбирают профиль SWF 9.

Числовая часть внешнего эталона displayobject_z из Ruffle (ревизия
02ba23c03a2c777d05ccc74af0cd5d733a23aebd) проверяется
[отдельным сценарием](../tests/fixtures/avm2/swf10/run_displayobject_z_trace.py)
без графической сцены и настройки Stage.scaleMode. Исходный полный ролик
вернул [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) (-5) в обоих движках. Сценарий сохраняет исходный
числовой метод и весь эталонный trace; обе оболочки документа (Sprite и
MovieClip) прошли числовую проверку. Полный ролик не принят; путь настройки Stage.scaleMode требует отдельной
диагностики.

Повторить из корня репозитория после настройки профиля player-images
из [урока AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md):

```sh
cmake --build build-r04 --target flashvm_tests_avm2_scene3d_translation flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_scene3d_translation$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTranslationMovie.as
git -C ruffle-asc sparse-checkout add tests/tests/swfs/avm2/displayobject_z
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline
python3 flashVM/tests/fixtures/avm2/swf10/run_displayobject_z_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline --movieclip-wrapper
```

Приёмка: [GitHub Actions 51871686449](https://github.com/bhgv/flashVM/actions/runs/51871686449)
на Linux x86-64 и ARM64, профиль player-images. На каждой архитектуре:
35 целевых тестов прошли (они входят в широкий пакет); 419 прошли,
16 штатно пропущены, 0 ошибок из 435 регрессий. 46 независимых компиляций
ASC (SWF 9 и 10, обе настройки оптимизации) дали 92 исполнения интерпретатором
и JIT на архитектуру: JIT использовал нативные входы без откатов в интерпретатор.
Тест переноса имел 9 нативных входов с обеими настройками ASC на обеих
архитектурах. Три проверки C89 геометрии/API/уроков прошли. Проверены
относительные пути и номера строк исходников в 30 изменённых страницах
справочников и уроков. Нативная сборка Windows и Android в этой серии не проверялась.

Открыты синхронизация масштабов и поворотов, привязка камеры, назначение всего
Transform, перспективная растеризация, границы, маски, ввод и семантика
Stage/Loader. Политика конечных пространственных значений указана явно;
совместимость нестандартных неконечных аргументов с Flash Player и внешние
сравнения изображений не установлены. R06 открыт.

## 0.2511 — R06 · Живые привязки Matrix3D через общий C ABI

[Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) возвращает тот же
привязанный объект. Второй владелец отклоняется (#2189), отвязанную
матрицу допустимо привязать снова. Чтение rawData/position, clone() и
относительные матрицы остаются независимыми копиями. Общие C89-функции
[привязки](FVM_SCENE3D_CLIP_BIND_MATRIX3D.ru.md),
[чтения](FVM_SCENE3D_CLIP_GET_MATRIX3D.ru.md) и
[записи](FVM_SCENE3D_MATRIX3D_SET.ru.md) обслуживают оба движка AVM2 и хосты.
Типизированные, динамические и связанные вызовы используют общий барьер
записи. Числовые set_pose/set_transform сохраняют независимость копий.
При отказе выделения сохраняются обе ссылки, affine и коэффициенты.
Полный и фоновый GC обходят обе ссылки и удаляют недостижимый цикл.

[Нативная регрессия](../tests/avm2_scene3d_attachment.cpp) перебирает границы
выделения, чужие контексты, числовые привязки/очистку, флаг вывода и оба GC
при обоих режимах строк. [SWF-тест](../tests/fixtures/avm2/swf10/MatrixAttachmentMovie.as),
[урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md) и
[урок C89](../examples/embedding/scene3d_clip/README.ru.md) показывают живую
идентичность, правку, независимые копии и отвязку. Повторение — по командам
ASC серии 0.2509 и в новых справочниках.

[Прогон GitHub Actions 51863740599](https://github.com/bhgv/flashVM/actions/runs/51863740599)
подтвердил начальную реализацию на Linux x86-64 и ARM64: по 418 успешных
из 434, 16 пропущенных, 0 ошибок, 34 целевых программы C++, три проверки
C89 и 80 запусков ASC/SWF на каждой архитектуре. Включён неизменённый
[TransformBasics](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics)
с зафиксированным выводом. Оба режима оптимизации ASC и оба движка совпали
с эталоном. Локальная среда была недоступна.

[Итоговая приёмка 51865631206](https://github.com/bhgv/flashVM/actions/runs/51865631206)
повторила все количества на обеих архитектурах с расширенным SWF-тестом
композиции/повторного входа через callback, новым уроком C89 живой записи
и документацией RU/EN. C-пример вывел live 80.000 20.000; оба движка
с обеими оптимизациями совпали с полной трассой тестов. Проверены пути
и номера строк 67 изменённых справочников и уроков. Генератор индексов
исходников определил 10 страниц текущей серии для обновления; несвязанные
страницы не изменяются.

Открыты обратная синхронизация скаляров с Matrix3D, присоединённая камера,
копирование Transform, перспективный вывод, viewport и попадание ввода;
весь geom_transform ещё не принят. Завершена часть привязок, но не весь
R06 и не весь профиль SWF 10.


## 0.2510 — R06 · Переходы Transform через null и текст Matrix3D

[Transform.matrix](AVM2_TRANSFORM_MATRIX.ru.md) в SWF 10 при записи null
поднимает локальную 2D-матрицу до Matrix3D; уже пространственная поза
не изменяется. [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) при
null сбрасывает локальную affine к единичной. Обе операции используют
существующий C89 ABI для преобразования и транзакционной записи. Два null
в независимом числовом API по-прежнему сохраняют affine. Поведение SWF 9
не изменено.

Строковое приведение Matrix3D теперь выдаёт [object Matrix3D];
getRelativeMatrix3D(null) — TypeError #2007 с точным текстом из
[эталона TransformBasics](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics).
Переходы сверены с
[записью geom_transform](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/geom_transform/output.txt).
Это частичное исправление, не приёмка всего внешнего корпуса: живое владение
Matrix3D, скаляры, камера, копирование Transform и вывод остаются открыты.

[Тест SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as),
[SWF 9](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as) и
[урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md)
проверяют новые переходы, текст и прежнюю ошибку SWF 9. Исходники
подготовлены через GitHub после отключения локальной среды. Воспроизводимая
проверка — сборка ASC и запуск в обоих движках по командам серии 0.2509.

[Прогон GitHub Actions 51861147601](https://github.com/bhgv/flashVM/actions/runs/51861147601)
подтвердил на Linux x86-64 и ARM64 по 417 успешных проверок из 433,
16 пропущенных, 0 ошибок; отдельно 33 программы C++ и три проверки C89,
72 запуска ASC/SWF в каждом профиле. У всех проверенных JIT-запусков были
нативные входы. Проверены относительные ссылки и номера строк 12 страниц
справочников и уроков; генератор ссылок не потребовал исправлений этих страниц.
Старые несвязанные страницы не переформатировались. Локальная сборка этой серии
не проводилась из-за отключения среды; подтверждение получено в CI.


## 0.2509 — R06 · Пространственный Transform AS3 и атомарные переходы 2D/3D

В SWF 10 [Transform.matrix3D](AVM2_TRANSFORM_MATRIX3D.ru.md) и
[Transform.getRelativeMatrix3D](AVM2_TRANSFORM_GETRELATIVEMATRIX3D.ru.md)
работают через общее нативное состояние клипа и C89 API в обоих движках.
Адаптер учитывает версию контейнера вызывающего ABC, обслуживает типизированные,
динамические обращения и связанные методы, сообщает о неперечисляемых
фиксированных членах и отклоняет новые члены для SWF 9.

[fvm_scene3d_clip_set_transform](FVM_SCENE3D_CLIP_SET_TRANSFORM.ru.md) копирует
все 16 коэффициентов binary32 и синхронизирует непроецированную affine XY
одной операцией. Неверный вход или отказ выделения сохраняют обе матрицы.
Запись affine удаляет пространственную копию; запись null удаляет позу,
сохраняя текущую XY. Независимый числовой set_pose сохраняет прежний контракт.
AS3 matrix возвращает null при явной позе, matrix3D — свежую управляемую копию
либо null.

[fvm_scene3d_clip_relative_pose](FVM_SCENE3D_CLIP_RELATIVE_POSE.ru.md) вычисляет
inverse(target_world) * source_world для реальных нативных клипов с учётом
начала содержимого scrollRect. Выходы C транзакционны. Адаптер AS3 выдаёт null
при отсутствии пространственной позы у источника и предков. Оба новых
C-вызова используют прежнее нативное хранилище и проверенную математику
без дублирования арифметики JIT.

[Нативная регрессия](../tests/avm2_scene3d_clip.cpp) проверяет смешанную
иерархию, относительные координаты, вырожденную и чужую цели, отказ выделения
на каждой границе первой записи, замены позы и возврата в 2D; очистка
сохраняет текущую affine. [SWF 10](../tests/fixtures/avm2/swf10/SpatialTransformMovie.as)
проверяет типизированные и динамические обращения, связанный метод, рефлексию
и исключения. [SWF 9](../tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as)
проверяет отсутствие новых членов, рефлексию и ошибки доступа. Оба компилируются
ASC с оптимизацией и без и запускаются в интерпретаторе и нативном JIT.
[Урок AS3](../examples/actionscript/swf10_spatial_tree/README.ru.md) и
[урок C89](../examples/embedding/scene3d_clip/README.ru.md) включают ожидаемый
вывод, правила владения и отдельные ссылки на API на двух языках.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_avm2_timeline flashvm_examples_embedding_scene3d_clip_main
ctest --test-dir build-r06 -R '^(flashvm_tests_avm2_scene3d_clip|flashvm_examples_embedding_scene3d_clip_main)$' -V
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline flashVM/tests/fixtures/avm2/swf10/SpatialTransformMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r06/flashvm_tests_avm2_timeline --swf-version 9 flashVM/tests/fixtures/avm2/swf9_spatial_gate/SpatialGateMovie.as
```

В уроке указана зафиксированная ревизия ASC. Affine XY не является
перспективной отрисовкой. Открыты взаимная синхронизация скаляров, копирование
всего Transform, привязка камеры, точная семантика null и относительного
scrollRect/Stage в Player, проецированные пиксели/границы/маски/ввод,
смешанные версии Loader и сериализация. R06 не завершён.

На локальном x86-64 прошли 33 программы регрессии C++, 56 запусков
компилированных SWF 10 (включая закреплённые Vector-тесты), четыре запуска
SWF 9 и 12 запусков трёх уроков AS3 в обоих движках и вариантах оптимизации.
Итого 72 запуска ASC/SWF. Для новых SWF 10, SWF 9 и урока пространственного
дерева нативных входов соответственно 7, 6 и 3 на запуск JIT; подмены
интерпретатором не было. Строгая компиляция C90/C++98 прошла, урок C89
напечатал relative 5.000 7.000 0.000, fallback 50.000 20.000, reset 10.000 20.000.
Два новых символа C ABI проверены через nm.

Дополнительно новые нативные операции и C++-регрессия отдельно прошли
ASan/UBSan при линковке с остальной headless-библиотекой без инструментирования
(проверка утечек отключена).

**Открытая проверка совместимости.** Внешний эталон
[TransformBasics из Shumway/Ruffle](https://github.com/ruffle-rs/ruffle/tree/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/from_shumway/avm2/flash/geom/matrix3d/TransformBasics) компилировался ASC с
оптимизацией и без и выполнялся в обоих движках. Все четыре сравнения трасс
с оригинальным Player выявили различия. Текущая реализация принимает одну
Matrix3D для двух клипов, так как сохраняет снимки; в Player повторная привязка
вызывает ArgumentError #2189. Преобразование Matrix3D в строку выдаёт
[object Object] вместо [object Matrix3D]; текст TypeError для null цели отличается
(код #2007 проверен нашим тестом). После успешной повторной установки второй
объект получает пространственную позу, тогда как эталон после отказа возвращает
null. Поэтому этот корпус пока не считается пройденным; нужна привязка
управляемого Matrix3D к одному владельцу, обновление при изменении матрицы
и точное строковое представление. Это четыре дополнительных сравнительных
запуска сверх 72 успешно проверенных.

[Проверка GitHub Actions 51858675041](https://github.com/bhgv/flashVM/actions/runs/51858675041)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 433 проверок прошли 417, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.
Дополнительно на каждой архитектуре прошли 72 положительных сравнения трасс
ASC/SWF и три проверки C89 API и уроков. Описанные выше четыре сравнения
TransformBasics остаются отдельными непройденными локальными проверками.

## 0.2508 — R06 · Снимки позы нативного клипа и пространственная цепочка предков

Три новые [операции C89](SCENE3D_CLIP.ru.md) связывают числовой пространственный
слой с реальными нативными узлами MovieClip: [`fvm_scene3d_clip_set_pose`](../include/flashvm/scene3d.h#L126),
[`fvm_scene3d_clip_get_pose`](../include/flashvm/scene3d.h#L134), [`fvm_scene3d_clip_world_pose`](../include/flashvm/scene3d.h#L148).
[Общая реализация](../src/capi/scene3d_clip.cpp) сохраняет независимую управляемую
копию Matrix3D в трассируемом закрытом состоянии клипа. Публикация атомарна;
после удаления ссылки следующие числовые запросы используют текущую affine.
Указатель вызывающего или изменяемая матрица скрипта не удерживается.

Мировая композиция обходит физические родительские связи, включает обычные
аффинные узлы, учитывает смещение содержимого scrollRect до пространственной
проекции, сообщает о наличии явной позы и отклоняет неверные, циклические
и чрезмерно длинные цепочки. Матрица binary32 и флаг записываются только
при успехе. Прежний аффинный вывод пока намеренно не изменён. Обычное
чтение affine сохраняет прежнюю семантику преобразования свойств и callback.

[Регрессия живого дерева](../tests/avm2_scene3d_clip.cpp) проверяет создание
реальных родителя и потомка, владение копией, смешанную иерархию, учёт Z при
смещении области показа, обратный выбор, трассируемые строки GC, откат при
отказе выделения для первой записи и замены, чужие контексты, неверные и
циклические цепочки, очистку и отсоединение. Строгая компиляция C++98 с
предупреждениями как ошибками прошла. [Урок C89 на русском](../examples/embedding/scene3d_clip/README.ru.md)
и [английском](../examples/embedding/scene3d_clip/README.md) печатает
pose 1 stage 70.000 43.500, затем pose 0 stage 40.000 37.000. Для трёх новых
функций есть отдельные справочные страницы RU/EN со ссылками на исходники,
урок, указатель API и каталог примеров.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_clip flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_clip_main flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_clip|scene3d_api)|flashvm_examples_embedding_scene3d_(clip|pick)_main)$' -V
```

Локальный x86-64 headless: прошли 33 теста C++, числовой тест ABI C90, оба
урока C89 и 60 запусков SWF, сгенерированных компилятором. Три новых символа
имеют неискажённые C-имена. Для нового нативного запроса нет отдельной
реализации интерпретатора и JIT; будущая диспетчеризация AS3 вызывает тот же
API. Прежние регрессии нативного JIT AVM2 повторены, а не заменены числовыми
проверками.

Остаются согласованные скаляры DisplayObject и Transform.matrix3D, привязка
перспективы, версии AS3, спроецированные пиксели, границы и попадание ввода.
Пространственная поза пока влияет только на новый числовой запрос, не на
вывод или прежний Transform.matrix. Перенос позы и Stage полностью не
приняты. R06 открыт.

[Проверка GitHub Actions 51856154725](https://github.com/bhgv/flashVM/actions/runs/51856154725)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре **из 433 проверок прошли 417, пропущено 16, ошибок нет**.
Прежние регрессии AVM2 подтвердили нативный JIT. Отдельный тест C ABI и
оба урока C89 также прошли на обеих архитектурах.

Документация дополнена [пофункциональным справочником геометрии](AVM2_SWF10_GEOMETRY_REFERENCE.ru.md):
41 конструктор и метод, каждый на русском и английском (82 страницы).
Указаны сигнатура, параметры, результат, изменения состояния, ошибки, владение,
поток выполнения, ограничения, ссылки на исходники и исполняемый фрагмент
с ожидаемой трассой. В README урока есть отдельная ссылка на каждый
демонстрируемый API. Все 41 фрагмент собраны в класс документа компилятором
ASC с оптимизацией и без. Четыре локальных запуска x86-64 (оба движка и
оба режима оптимизации) дали ожидаемые трассы; в каждом JIT-прогоне 44
нативных входа без fallback. Дополнение Markdown сделано после CI, исходники
движка и тестов не изменены.

## 0.2507 — R06 · Общая пространственная математика и интерфейс C89

Числовая основа R06 реализована в
[scene3d_math.cpp](../src/avm2/scene3d_math.cpp) поверх существующих
Matrix3DData и Vector3DData. Преобразует аффинную матрицу в однородную,
составляет преобразования родителя и потомка, вычисляет относительное
преобразование, проецирует с заданным центром камеры и восстанавливает
локальные x/y наклонной плоскости по экранному пикселю. Обратный расчёт
работает при схлопнутой локальной оси Z, отклоняет пересечение в
плоскости глаза и вырожденную проекцию. Неверные и бесконечные входы
не публикуют неверные координаты.

[Интерфейс встраивания C89](../include/flashvm/scene3d.h) предоставляет
[fvm_scene3d_from_affine](../include/flashvm/scene3d.h#L70), [fvm_scene3d_compose](../include/flashvm/scene3d.h#L77), [fvm_scene3d_relative](../include/flashvm/scene3d.h#L87),
[fvm_scene3d_project](../include/flashvm/scene3d.h#L99) и [fvm_scene3d_unproject](../include/flashvm/scene3d.h#L111).
[Реализация](../src/capi/scene3d.cpp) использует общую математику
с проверками указателей, коэффициентов и сохранением выходов при
отказе. Данные принадлежат вызывающему; контекст VM, выделение,
callback и графическое устройство не нужны. Матрицы имеют коэффициенты
binary32, камера хранит double. Это общий C ABI для будущего
подключения сцены; существующее аффинное преобразование 2D сохраняется.

Добавлены [руководство](SCENE3D_MATH.ru.md) /
[EN](SCENE3D_MATH.md) и [урок выбора плоскости](../examples/embedding/scene3d_pick/README.ru.md) /
[EN](../examples/embedding/scene3d_pick/README.md) с двуязычными
построчными комментариями, владением, обработкой ошибок и ожидаемым
выводом. В заголовках геометрии, проекции и AMF3 добавлены русские
пояснения полей и удерживаемого состояния.

```sh
cmake -S flashVM -B build-r06 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-r06 --target flashvm_tests_avm2_scene3d_math flashvm_tests_scene3d_api flashvm_examples_embedding_scene3d_pick_main
ctest --test-dir build-r06 -R '^(flashvm_tests_(avm2_scene3d_math|scene3d_api)|flashvm_examples_embedding_scene3d_pick_main)$' -V
```

[Числовой тест](../tests/avm2_scene3d_math.cpp) проверяет 357 наклонных
точек, смешанные иерархии, относительные координаты, однородные матрицы,
вырождения и случаи плоскости глаза. [Тест на C](../tests/scene3d_api.c)
проверяет экспорт C, иерархию, проекции, обратный выбор, совпадение
указателей и отказ без изменения результата. Локально прошли
строгие сборки C90/C++98, ASan/UBSan с выключенной проверкой утечек,
а также связывание с полной headless библиотекой x86-64.
Урок выводит stage 58.333 38.889 и local 25.000 10.000.

R06 остаётся частичным. Реальные z/scaleZ/rotationX/rotationY
DisplayObject, Transform.matrix3D и прикрепляемая перспектива,
спроецированные границы, общие координаты вывода и ввода, маски
и интеграция устройств ещё требуют реализации и проверки.
Поддержка Stage3D пока не заявляется.

Полный локальный выборочный прогон прошли 32 программы C++,
регрессия ABI на C, урок C и 60 запусков SWF из ASC.
Новые экспортированные символы C без искажения имён проверены nm.

[Проверка GitHub Actions 51854127471](https://github.com/bhgv/flashVM/actions/runs/51854127471)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 432 проверок прошли 416, пропущено 16, ошибок нет**.
Оба прогона подтвердили регрессии нативного JIT AVM2.
Тест пространственного ABI C89 и исполняемый урок также прошли на обеих
архитектурах (две отдельные проверки сверх набора из 432). Для пяти функций
созданы отдельные страницы справочника на каждом языке, связанные с
руководством и уроком; синтаксис C89 и относительные ссылки проверены после CI.

## 0.2506 — R04 и R05 · Dictionary AMF3 и ориентации матриц

[Dictionary AMF3](../src/avm2/amf3_dictionary.hpp) добавляет маркер 0x11
для кодировки объектов ByteArray 3 начиная с SWF 10.
[Чтение](../src/avm2/amf3_read_dictionary.inc) и
[запись](../src/avm2/amf3_write_dictionary.inc) сохраняют флаг слабых
ключей, строковые и сериализуемые объектные ключи, циклы и повторные
ссылки. Запись снимает копию живых пар под корнями GC и различает
объекты независимо от изменения индексов сборщиком. Целочисленные
ключи записываются десятичной строкой. При совпадении целого ключа и
строки возникает #2004, сохраняются исходные ByteArray, позиция и словарь.
Другие примитивные ключи, неподдерживаемые классы, AMF0 Dictionary,
SOL и транспорт без версии остаются вне реализации.

[Компоненты Matrix3D](../src/avm2/matrix3d_components.cpp) и их
[типизированная связь с AVM2](../src/avm2/matrix3d_component_values.cpp)
добавляют decompose и recompose с Orientation3D.EULER_ANGLES,
AXIS_ANGLE и QUATERNION. Три Vector3D независимы от исходной матрицы.
Проверены знаковые дробные переносы, неравномерный масштаб,
нечётное отражение по Z, вырождение и восстановление осей.
Аффинная декомпозиция отбрасывает сдвиг и перспективу, при нулевых
масштабах выбирает детерминированный базис. Учтены
[эталонные трассы композиции](https://github.com/ruffle-rs/ruffle/blob/358beabf5a49807bafd0122a73ff62514ceb4b9a/tests/tests/swfs/avm2/matrix3d_compose/output.txt)
и [граничные случаи](https://github.com/ruffle-rs/ruffle/blob/7d0d83720234d77654ed56eaabf0bcc7230bd1a5/tests/tests/swfs/avm2/matrix3d_recompose_edge_cases/output.txt).
Orientation3D включён в существующее ограничение допуска SWF 10.

[Интерполяция](../src/avm2/matrix3d_interpolate.cpp) добавляет
статический interpolate и метод interpolateTo: линейный перенос,
нормализованное кватернионное вращение по короткой дуге, безопасное
совмещение входов и выхода, отказ при некорректном повороте. Исходные
масштабированные базисы влияют на извлечённый поворот. Масштаб и сдвиг
эта реализация не интерполирует.
[Эталон более поздней версии](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/matrix3d_interpolate/output.txt)
использован для числового примера, полного совпадения с Player 10
на всех входах пока нет.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_dictionary_amf flashvm_tests_avm2_matrix3d_components flashvm_tests_avm2_matrix3d_interpolate flashvm_tests_avm2_vector_nested flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(dictionary_amf|matrix3d_components|matrix3d_interpolate)' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as flashVM/examples/actionscript/swf10_*/*.as
```

[Тест AMF](../tests/avm2_dictionary_amf.cpp) сверяет байты, ключи,
усечения, лимиты, слабый/сильный GC, версию и отказы.
[Тест компонент](../tests/avm2_matrix3d_components.cpp) сверяет 27 трасс,
восемь ошибок и числовые обратные преобразования.
[Тест интерполяции](../tests/avm2_matrix3d_interpolate.cpp)
сверяет пять трасс, шесть ошибок и повороты включая короткие дуги.
Оба движка выполняют одинаковые проверки с нативными входами
при наличии JIT. Независимый ASC компилирует настоящий ABC SWF 10
в обоих режимах оптимизации для
[ComponentsMovie](../tests/fixtures/avm2/swf10/ComponentsMovie.as),
[DictionaryMovie](../tests/fixtures/avm2/swf10/DictionaryMovie.as)
и [InterpolationMovie](../tests/fixtures/avm2/swf10/InterpolationMovie.as).

Локально на Linux x86-64 без графического вывода прошла 31 тестовая
программа и 60 запусков ASC (13 тестовых случаев и два урока,
две настройки оптимизации, два движка). Новые исходники компонент, интерполяции и кодека прошли
строгие проверки C++98. Изолированные изменения Dictionary
прошли ASan/UBSan с выключенной проверкой утечек.

### Вложенные типизированные контейнеры

[Связывание типов Vector](../src/avm2/vector_types.cpp) поддерживает два
уровня `Vector.<Vector.<T>>` для int, uint, Number, *, Object и
flash.geom.Vector3D. Два прохода разрешают ссылки TypeName вперёд.
Статический и динамический типы получают один класс и общее полное имя.
Изначально строки равны null. Внешний вектор проверяет точный внутренний
тип и сохраняет ссылки при сборке мусора. При несовместимой строке
возникает #1034, старое значение сохраняется. Статическое использование
и динамическое создание третьего уровня возвращают [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48).
Запись вложенной специализации в AMF3 завершается отказом до публикации
байтов, пока нет поддержки псевдонимов вложенных классов. Граф с обычными
одноуровневыми векторами внутри `Vector.<*>` по-прежнему поддерживается.

[Тест SWF](../tests/avm2_vector_nested.cpp) проверяет по 17 строк и три
ошибки на движок, отказ для SWF 9, идентичность повторных типов, цикл с
общей строкой, перечисление, отказ при лишней глубине и сериализации.
[Фильм ASC](../tests/fixtures/avm2/swf10/NestedVectorMovie.as) охватывает
все шесть базовых типов и проверяет 12 строк с оптимизацией и без неё.
На Linux x86-64 прошли оба движка, каждый вариант дал пять нативных
входов. Под ASan и UBSan с отключённой проверкой утечек прошли
avm2_vector_nested, avm2_vector, avm2_vector_amf и avm2_vector_collections.

### Руководства API и исполняемые уроки

Добавлены двуязычные руководства [геометрия](AVM2_SWF10_GEOMETRY.ru.md) /
[EN](AVM2_SWF10_GEOMETRY.md) и [типизированные контейнеры и AMF3](AVM2_SWF10_CONTAINERS.ru.md) /
[EN](AVM2_SWF10_CONTAINERS.md).
[Урок пространственной проекции](../examples/actionscript/swf10_geometry/README.ru.md) /
[EN](../examples/actionscript/swf10_geometry/README.md) и
[урок общего типизированного графа](../examples/actionscript/swf10_typed_data/README.ru.md) /
[EN](../examples/actionscript/swf10_typed_data/README.md) содержат построчные RU/EN комментарии,
команды компиляции, ссылки API, ожидаемый вывод, владение и ограничения.
Оба урока выполняются ASC harness в обоих движках при двух настройках оптимизации.

R04 и R05 остаются частичными. Произвольные специализации Vector глубже двух уровней,
полная семантика дженериков, прочие ключи Dictionary и варианты AMF,
Matrix3D.pointAt и Utils3D.pointTowards, точное поведение при
бесконечных и вырожденных входах и интеграция сцены R06 ещё открыты.

[Проверка GitHub Actions 51853363389](https://github.com/bhgv/flashVM/actions/runs/51853363389)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 431 проверок прошли 415, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2505 — R05 · Matrix3D, перспектива и однородная проекция

[Matrix3D](../src/avm2/matrix3d.cpp) хранит коэффициенты binary32 по
столбцам, выдаёт независимые rawData и position, определитель,
clone, identity, transpose и invert. При вырождении invert сохраняет
исходную матрицу. Append и prepend поддерживают полное произведение
матриц, перенос, масштаб и вращение с дополнительной точкой поворота.
transformVector, deltaTransformVector и transformVectors используют
одну числовую реализацию для обоих движков.
[Математический слой](../src/avm2/matrix3d_math.cpp) сохраняет
дробные координаты и однородную строку при произведениях 4x4.

Автономная [PerspectiveProjection](../src/avm2/perspective.cpp)
имеет начальный угол обзора 55 градусов на поверхности шириной
500 пикселей, копируемый Point центра и взаимное преобразование
фокусного расстояния и угла. Неверные границы дают #2182 или #2186,
нулевой центр даёт #2007. toMatrix3D возвращает новую матрицу
с глубиной в однородной координате. Центр будет учтён при интеграции
камеры с деревом сцены в R06.

[Utils3D](../src/avm2/utils3d.cpp) реализует projectVector и
projectVectors для типизированных числовых буферов, сохраняет UV,
записывает обратную однородную глубину в T и увеличивает короткие
нефиксированные буферы. Проверяются null, типы и длина фиксированных
буферов.

Воспроизведение с профилем SWF 10 и указанной в 0.2504 ревизией ASC.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_matrix3d flashvm_tests_avm2_utils3d flashvm_tests_avm2_projection flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(matrix3d|utils3d|projection)$' -V
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

[Тесты матриц](../tests/avm2_matrix3d.cpp) сверяют 32 трассы и восемь
ошибок, включая вырождение и вращение вокруг ненулевой точки.
[Тест проекции](../tests/avm2_projection.cpp) сверяет четыре фокусных
расстояния с [независимым эталоном](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/perspective_projection/output.txt),
четыре трассы и шесть ошибок.
[Тест Utils3D](../tests/avm2_utils3d.cpp) сверяет семь трасс и пять
ошибок, включая записанные
[значения проекции](https://github.com/ruffle-rs/ruffle/blob/02ba23c03a2c777d05ccc74af0cd5d733a23aebd/tests/tests/swfs/avm2/utils3d/output.txt).
Все три проверяют допуск SWF 10 и входы в нативный код при наличии JIT.
Собственные программы [Matrix3DMovie](../tests/fixtures/avm2/swf10/Matrix3DMovie.as),
[ProjectionMovie](../tests/fixtures/avm2/swf10/ProjectionMovie.as) и
[Utils3DMovie](../tests/fixtures/avm2/swf10/Utils3DMovie.as)
выполняют настоящий ABC компилятора ASC в обоих режимах.

R05 остаётся частичным: декомпозиция, рекомпозиция, ориентации,
интерполяция и наведение ещё не приняты в этой версии. Интеграция
сцен R06 и обратная проекция при выборе, GPU, оставшиеся API и
полная проверка нечисловых и бесконечных координат не завершены.

Локально на Linux x86-64 без графического вывода прошли 26 тестовых
программ и 36 запусков ASC (девять случаев, два режима оптимизации
и два движка). Новые исходники прошли строгую проверку синтаксиса
C++98 с предупреждениями как ошибками.

[Проверка GitHub Actions 51852015373](https://github.com/bhgv/flashVM/actions/runs/51852015373)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 427 проверок прошли 411, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2504 — R04 и R05 · ASC, слабые ключи Dictionary и Vector3D

[Независимые тесты ASC](../tests/fixtures/avm2/swf10/run_asc_trace.py)
выявили ошибку #1065 при поиске Vector через Multiname с открытым
пространством, AS3 и __AS3__.vec. [Поиск фабрики](../src/avm2/builtin_names.cpp)
теперь распознаёт пакет в наборе пространств до applytype.
Для статического TypeName сохраняется проверка квалифицированной базы.
Удаление числового свойства Vector возвращает успех и оставляет элемент
на месте. Поиск в ссылочном векторе принимает аргумент Object.

[Dictionary](../src/avm2/library_dictionary.cpp) со слабым ключом ранее
удерживал значение и после исчезновения ключа. Теперь после финальной
маркировки [сборщик владельца](../src/gc/common/weak_object.cpp) удаляет
ссылку на значение из закрытой пары. При отсутствии других ссылок
значение освобождается на следующем проходе. Сильная обратная ссылка
из значения на ключ по-прежнему удерживает его.
[Тест](../tests/avm2_dictionary_gc.cpp) охватывает оба движка, оба сборщика,
оба режима строк, восстановление финализатором, повторное использование
ячейки и завершение контекста. Отдельная проверка правки GC воспроизвела
старую ошибку и прошла с ASan/UBSan на Linux x86-64 без проверки утечек.

[Vector3D](../src/avm2/vector3d.cpp) поддерживает x/y/z/w, length,
lengthSquared, три общие оси, clone, toString, скалярное и векторное
произведения, нормализацию, проекцию, угол и расстояние.
[Математические операции](../src/avm2/vector3d_math.cpp) сохраняют
дробные координаты. Асимметрия четвёртой координаты nearEquals повторяет
[записанный вывод Player](https://github.com/ruffle-rs/ruffle/blob/4e689c6c17dbf62273f611a5fa8bb7d3c00650a3/tests/tests/swfs/avm2/vector3d/output.txt#L212-L224).
[Тест SWF](../tests/avm2_vector3d.cpp) сверяет 43 строки и семь ошибок
на движок, GC и отказ SWF 9. `Vector.<Vector3D>` поддерживает null,
точную идентичность класса и проверку присваивания. Для этой новой
специализации остаётся AMF3. Другие классы, все приоритеты пространств
имён и API поздних версий требуют дальнейшей работы. R04 и R05 открыты.

Для воспроизведения нужны профиль player-images ниже, Java и Python 3.
Исходники Ruffle заданной ревизии дают объявления при компиляции.
ВМ загружает только собранные тестовые SWF. Собственные документы
[VectorMovie](../tests/fixtures/avm2/swf10/VectorMovie.as) и
[Vector3DMovie](../tests/fixtures/avm2/swf10/Vector3DMovie.as) дополнены
четырьмя внешними примерами с эталонными трассами. Внешние бинарные
файлы в репозиторий не добавляются.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector3d flashvm_tests_avm2_dictionary_gc flashvm_tests_avm2_timeline
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_(vector3d|dictionary_gc)$' -V
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals tests/tests/swfs/avm2/{vector_enumeration,vector_int_access,vector_int_delete,array_vector_null_callback}
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
cases=flashVM/tests/fixtures/avm2/swf10
python3 "$cases/run_asc_trace.py" --ruffle ruffle-asc --runner build-r04/flashvm_tests_avm2_timeline --vector-oracles "$cases"/*.as
```

Локально на Linux x86-64 без графики прошли 23 тестовые программы
и 24 запуска SWF из ASC (шесть примеров, два режима оптимизации, интерпретатор
и нативный JIT). Проверен вывод скомпилированного ABC. Каталог Adobe
playerglobal и аппаратный GPU в эту проверку не входят.

[Проверка GitHub Actions 51850940541](https://github.com/bhgv/flashVM/actions/runs/51850940541)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 424 проверок прошли 408, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2503 — R04 · Обратные вызовы, splice и sort у Vector

[Методы](../src/avm2/vector_callbacks.cpp) map, filter, some, every и
forEach запоминают начальную длину и читают элементы при обходе.
Сборщик мусора видит текущий элемент, индекс, получатель, результат
вызова и создаваемый вектор. Предикаты проверяют строгое логическое
значение. В SWF 10 прямой вызов AS3::map выполняет обработчик и возвращает
undefined. Публичный map создаёт Vector исходной специализации.

[Splice](../src/avm2/vector_splice.cpp) возвращает удалённые элементы
в Vector переменной длины и поддерживает отрицательные смещения и
количество удаляемых элементов. Сохранена особенность SWF 10, позволяющая
изменить длину фиксированного вектора через splice с сохранением fixed.
Приведение после переноса хвоста может вызвать пользовательский код,
поэтому при каждой вставке границы проверяются повторно.
[Sort](../src/avm2/core_calls.inc) использует [сортировку Array](../src/avm2/array_sort.cpp)
для чисел, текста, обратного порядка, проверки уникальности, возврата
индексов и вызова компаратора. Прямой вызов AS3::sort возвращает сам вектор.
Оба движка используют общие обработчики AVM2. Предел версии SWF сохранён.

Поведение сверено с [VectorImpl.as](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as),
[VectorClass-impl.h](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h)
и [версионными условиями AVMPlus](https://github.com/adobe/avmplus/blob/master/core/AvmCore.cpp#L5950-L5973).
Тесты [обработчиков](../tests/avm2_vector_callbacks.cpp), [splice](../tests/avm2_vector_splice.cpp)
и [сортировки](../tests/avm2_vector_sort.cpp) используют собственный байткод SWF 10.

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector_callbacks flashvm_tests_avm2_vector_splice flashvm_tests_avm2_vector_sort
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector_(callbacks|splice|sort)$' -V
```

Локальные прогоны Linux x86-64 прошли в интерпретаторе и нативном JIT.
Проверены 13 фильмов с обработчиками, 16 результатов splice, четыре
ошибки splice, GC, изменение при приведении, передача исключений и
лимиты работы. Нужны отдельные проверки извлечённых методов AS3,
смешанных пространств имён, независимого компилятора, порядка элементов
при равных ключах и других типов Vector. R04 остаётся открытым.

[Проверка GitHub Actions 51850135057](https://github.com/bhgv/flashVM/actions/runs/51850135057)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 422 проверок прошли 406, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2502 — R04 · Приведение, методы, перебор и AMF3 для Vector

[Приведение к тому же типу](../src/avm2/vector_conversion.cpp) сохраняет
объект и fixed. Для другого Vector, Array или индексируемого объекта
движок читает длину один раз и последовательно приводит элементы,
удерживая новый результат переменной длины от сборки мусора. Четыре
формы вызова используют [общий C ABI](../src/avm2/handlers.cpp) в обоих
режимах. При [переборе](../src/avm2/enumeration.cpp) курсор начинается
с единицы, числовые ключи с нуля, а значения читаются в момент обращения.
Уменьшение длины завершает перебор для устаревшего курсора.

К [операциям с началом Vector](../src/avm2/vector_value.cpp) добавились
shift и unshift. [Методы](../src/avm2/vector_methods.cpp) включают reverse,
slice, concat, indexOf, lastIndexOf, join, toString и toLocaleString.
В SWF 10 concat добавляет блоки аргументов в обратном порядке согласно
[историческому поведению AVMPlus](https://github.com/adobe/avmplus/blob/master/core/VectorImpl.as).
Join ограничивает рекурсию и сохраняет встроенные нулевые байты.

[Чтение](../src/avm2/amf3_read_vector.inc) и [запись](../src/avm2/amf3_write_vector.inc)
ByteArray AMF3 поддерживают маркеры 0x0d–0x10, числа в сетевом порядке,
fixed, ссылки на строки и объекты, циклы. Маркер объектов различает
звёздочку (*) и Object без имени. Нужен скрипт с известной версией SWF
от 10. Другие псевдонимы классов, AMF0, SOL и транспорт без версии не охвачены.

С профилем player-images ниже запустить тесты [коллекций](../tests/avm2_vector_collections.cpp),
[методов](../tests/avm2_vector_methods.cpp) и [формата AMF3](../tests/avm2_vector_amf.cpp).

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector flashvm_tests_avm2_vector_collections flashvm_tests_avm2_vector_methods flashvm_tests_avm2_vector_amf
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector(_collections|_methods|_amf)?$' -V
```

Локальные тесты Linux x86-64 без графики прошли в интерпретаторе и
нативном JIT без fallback. Тесты коллекций и методов проверяют 19 и 28
строк trace, пять и три ошибки на режим, а также лимит работы. Для AMF3
проверены эталонные байты, GC, обрезанные данные, ограничения и отказ
SWF 9. В R04 остаются методы с обратными вызовами, splice, sort, другие
классы элементов, вложенные типы, компилятор и независимые SWF.

[Проверка GitHub Actions 51849342842](https://github.com/bhgv/flashVM/actions/runs/51849342842)
использовала те же исходники и тесты на Linux x86-64 и ARM64.
На каждой архитектуре в наборе AVM2, SWF, изображений, потоков, каналов
и мьютексов **из 419 проверок прошли 403, пропущено 16, ошибок нет**.
Оба прогона подтвердили работу нативного JIT на новых примерах.

## 0.2501 — R04: пять специализаций Vector и applytype

[Связывание типов Vector](../src/avm2/vector_types.cpp) разрешает встроенную
фабрику `__AS3__.vec::Vector` и статические имена `Vector.<int>`,
`Vector.<uint>`, `Vector.<Number>`, `Vector.<*>`, `Vector.<Object>`.
ABC applytype (0x53) использует общий [обработчик вызова C ABI](../src/avm2/handlers.cpp)
из интерпретатора и нативного JIT. Каждая специализация имеет свой объект
класса и точный ссылочный тип; `Vector.<*>` и `Vector.<Object>` различаются.
Нереализованные параметры класса не подменяются Object.
Связывание и создание встроенных классов ограничены версией SWF 10 и выше.

[Плотное хранилище](../src/avm2/vector_value.cpp) поддерживает конструктор
length/fixed, чтение и запись канонических беззнаковых индексов (включая
добавление на позиции length), аксессоры length/fixed, push и pop.
Числовые элементы первоначально равны нулю, ссылочные — null.
Присваивание использует существующее приведение AS3, push временно удерживает
приведённые значения в корнях до изменения размера.
[Общий обход ссылок GC](../src/gc/common/edges.cpp) учитывает объекты и строки
элементов. Рост ёмкости и копирование учитывают существующие лимиты памяти
и работы. Реализация оригинальная; для проверки значений по умолчанию,
фиксированной длины и pop использована [семантика AVMPlus](https://github.com/adobe/avmplus/blob/master/core/VectorClass-impl.h).

[Исполняемый тест](../tests/avm2_vector.cpp) охватывает пять идентификаторов
класса, 20 значений трассы, типизированный глобальный слот, семь ошибок
исполнения, проверку версии/стека и сборку мусора с живыми объектами/строками.
Сборка и запуск в профиле player-images ниже:

```sh
cmake --build build-r04 --target flashvm_tests_avm2_vector
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_vector$' -V
```

Проверка: локальная проверка синтаксиса C++98, в том числе -Wall/-Wextra
для новых модулей, прошла. Дополнительная автономная проверка структуры ABC
теста и статического связывания типов под ASan/UBSan прошла (проверка
утечек локально недоступна).
[Нативный CI 51847526053](https://github.com/bhgv/flashVM/actions/runs/51847526053)
подтвердил три специализированных теста Vector, TypeName и памяти домена и
выбранные регрессии SWF/AVM2/кодеков/worker/каналов/мьютексов на Linux
x86-64 и ARM64: **400 пройдены, 16 пропущены, 0 упали из 416**
на каждой архитектуре. Специализированный тест подтвердил нативный JIT
без fallback. Проверочная ветка содержит идентичные исходники и тесты.
Это подмножество: параметры других авторских/нативных ссылочных классов,
вложенные специализации исполнения, преобразования из других контейнеров,
остальные методы Vector, перебор, сериализация AMF3 Vector и генерация
байткода компилятором ещё открыты. R04 не закрыт.

## 0.2500 — R04: ограниченный разбор ABC TypeName

Парсер ABC 46.16 сохраняет базу и единственный аргумент TypeName, а не
пропускает операнды. Проверяются арность, ненулевая база и оба индекса пула;
нулевой аргумент обозначает тип *. [Проверка графа имён](../src/avm2/generic_names.cpp)
разрешает ссылки вперёд, отклоняет параметризованную базу и выявляет циклы
аргументов за линейное время без рекурсии. Временный массив отметок ограничен
бюджетом памяти ABC. Связывание фильма допускает эти записи начиная с SWF 10;
для SWF 9 возвращается UNSUPPORTED. Разбор TypeName — необходимый шаг, а не
утверждение о доступности Vector при исполнении. Связывание классов, applytype,
типизированные операции Vector и AMF3 остаются открытыми.

[Тест](../tests/avm2_generic_names.cpp) проверяет пять сохранённых ссылок,
восемь ошибочных записей, цепочки из 6000 узлов вперёд и с циклом, лимит памяти,
допуск SWF 9/10 и фактическое исполнение инициализатора с неиспользуемым
пулом TypeName интерпретатором и нативным JIT. Повторить в указанном ниже
профиле: `cmake --build build-r04 --target flashvm_tests_avm2_generic_names`
и `ctest --test-dir build-r04 -R '^flashvm_tests_avm2_generic_names$' -V`.

Проверка: локальные проверки синтаксиса C++98 и дополнительная проверка
графа из 100 000 узлов под ASan/UBSan прошли (проверка утечек локально недоступна).
[Нативный CI 51845733709](https://github.com/bhgv/flashVM/actions/runs/51845733709)
подтвердил специализированные тесты TypeName и памяти домена и выбранные
регрессии SWF/AVM2/кодеков/worker/каналов/мьютексов на Linux x86-64 и ARM64:
**399 пройдены, 16 пропущены, 0 упали из 415** на каждой архитектуре.
Проверочная ветка содержит идентичные исходники среды исполнения и тестов.
[Сборка с зависимостями 51846424941](https://github.com/bhgv/flashVM/actions/runs/51846424941)
также прошла сборку и запуск Linux/Windows/macOS и компиляцию Android ARM64;
это не проверка исполнения TypeName или Vector на этих платформах.

## 0.2499 — R04: проверяемая память домена AVM2

SWF 10 допускает десять ABC-инструкций памяти домена `li8/li16/li32/lf32/lf64`
и `si8/si16/si32/sf32/sf64` с проверкой операндов и существующим общим вызовом
из интерпретатора и JIT через C ABI. [Операции активации](../src/avm2/domain_memory_ops.cpp)
преобразуют операнды до выбора буфера, затем проверяют весь диапазон.
Чтение 8/16 бит беззнаковое, 32 бит — знаковое. Вещественные операции используют
IEEE binary32/binary64. Инструкции работают в little-endian независимо от
ByteArray.endian и не меняют курсор.

[Привязка домена](../src/avm2/domain_memory.cpp) реализует ApplicationDomain.domainMemory
и MIN_DOMAIN_MEMORY_LENGTH (1024) для SWF 10. До назначения ByteArray в домене
используется закрытый нулевой буфер; null освобождает привязку. Домен удерживает
буфер сильной ссылкой, обратные подписки слабые. Изменение размера и замена
данных zlib проверяются до фиксации. Общий ApplicationDomain использует один
буфер в пределах контекста владельца. Общая память ByteArray между контекстами
worker и атомарные операции остаются открытыми.

[Тест памяти домена](../tests/avm2_domain_memory.cpp) охватывает FWS/CWS,
десять инструкций, ошибки границ и типов, знаковость и особые значения IEEE,
независимые и явно общие домены, GC и слабые подписки.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_domain_memory
ctest --test-dir build-r04 -R '^flashvm_tests_avm2_domain_memory$' -V
```

[Нативный CI 51843738081](https://github.com/bhgv/flashVM/actions/runs/51843738081)
подтвердил Linux x86-64 и ARM64 до публикации: 23 значения трассы, FWS/CWS,
20 отказов загрузки, 7 ошибок исполнения на режим и изоляцию доменов,
с нативным JIT без fallback. Регрессии SWF/AVM2/кодеков/worker/каналов/мьютексов
на каждой архитектуре: **398 пройдены, 16 пропущены, 0 упали из 414**.
После сборки соответствующих тестовых программ выборку можно повторить:

```sh
ctest --test-dir build-r04 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_|.*worker.*|.*channel.*|.*mutex.*)' --output-on-failure
```

Временная CI-ветка содержала те же исходники и тесты, что и master `85cceeee`.
[Сборка с зависимостями 51844531928](https://github.com/bhgv/flashVM/actions/runs/51844531928)
также прошла сборку и запуск на Linux, Windows и macOS и компиляцию Android ARM64.
Выполнение новой функции на Windows, macOS и Android пока не подтверждено.
R04 остаётся открытым для Vector, параметризованных типов, Dictionary и
оставшейся семантики AMF3. Полная совместимость SWF 10 или выше не заявляется.

## 0.2498 — R01: переносимость отмены worker

Предыдущая Windows-сборка Bundled dependencies остановилась на
GCC-специфичных операциях `__ATOMIC_ACQUIRE` / `__ATOMIC_RELEASE` в C worker.
Новый [платформенный флаг](../ports/stop_flag.h) сохраняет acquire/release
для GCC/Clang, использует [interlocked MSVC](https://learn.microsoft.com/en-us/cpp/intrinsics/interlockedcompareexchange-intrinsic-functions)
на Microsoft и не захватывает второй мьютекс при проверке отмены под
мьютексом канала. [Приватная запись worker](../src/capi/worker_state.h)
вынесена из [реализации жизненного цикла](../src/capi/worker_c.c).
Публичный ABI не изменён; интерпретатор и JIT используют существующий
общий механизм кооперативной отмены.

[Тест отмены каналов](../tests/worker_stop_channel.c): 16 повторов
для send/recv ожидающего worker и отмены до старта (64 нативных потока).
Проверяет повторный stop, реальное исключение отмены, неизменность очереди,
снятие регистрации ожидания. Канал не закрывается для пробуждения worker.
[Справочник остановки worker](WORKER_CANCELLATION.ru.md) разделяет
скриптовую обёртку и прямой блокирующий C API.

```sh
cmake --build build-r03 --target flashvm_tests_worker_stop_channel
ctest --test-dir build-r03 -R '^flashvm_tests_worker_stop_channel$' -V
```

Linux x86-64 Release, player-images, без StyxRPC: **397 пройдены,
16 пропущены, 0 упали из 413** тестов SWF/AVM2/кодеков/worker/каналов/мьютексов,
включая предыдущий тест знакового расширения в нативном JIT.
Bundled dependencies [51840668567](https://github.com/bhgv/flashVM/actions/runs/51840668567) затем прошёл сборку и запуск desktop Linux, Windows и macOS, а также компиляцию Android ARM64. Это подтверждает сборку/запуск, а не исполнение тестов worker на всех четырёх целях.

## 0.2497 — R03/R04: подсказки рендера и знаковое расширение AVM2

FileAttributes SWF 10 сохраняет UseDirectBlit (0x40) и UseGPU (0x20)
как подсказки по [спецификации SWF v10, с. 60](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=60).
[Чтение документа](../src/swf/document.hpp) отклоняет зарезервированные
биты и эти подсказки у старых контейнеров. [C-запрос метаданных](../src/swf/movieclip_timeline.cpp)
возвращает те же флаги у корня и отдельного клипа после GC.
GPU backend не выбирается и не обещается; программный рендерер работает
по-прежнему.

AVM2 принимает инструкции Player 10 `sxi1` (0x50), `sxi8` (0x51),
`sxi16` (0x52), описанные в [справочнике операций памяти AS3](https://airsdk.dev/reference/actionscript/3.0/avm2/intrinsics/memory/package-detail.html).
[Декодер](../src/avm2/instruction_decode.cpp) проверяет исходную версию
контейнера в плане, верификатор учитывает один вход и знаковый целочисленный
выход. Пока допуск ограничен профилем SWF 10 и выше; точное разграничение
версий Player и каталогов ещё не выполнено. [Скалярная операция](../src/avm2/scalar.cpp)
маскирует младшие биты и вычисляет знаковый результат определённой
беззнаковой арифметикой. Преобразования примитивов и объектов идут
существующим числовым путём. Оба движка вызывают один C ABI
[`fvm_abc_numeric`](../src/avm2/handlers.cpp#L99) из [handlers.cpp](../src/avm2/handlers.cpp);
отдельные реализации инструкций для каждого процессора не нужны.

[Тест](../tests/avm2_swf10_scalar_hints.cpp) проверяет 17 случаев
(границы, отброшенные старшие биты, преобразования примитивов),
все четыре комбинации подсказок, FWS/CWS, оба режима, корень и отдельный
клип после GC. 544 сравнения трасс в 32 запусках инициализатора;
нативный JIT без входов в интерпретатор или fallback.
Девять ошибочных фильмов проверяют старые версии, резервные биты и
нехватку операндов при проверке и транзакционном импорте.

Воспроизведение в сборке player-images (та же конфигурация, что ниже):

```sh
cmake --build build-r03 --target flashvm_tests_avm2_swf10_scalar_hints
ctest --test-dir build-r03 -R '^flashvm_tests_avm2_swf10_scalar_hints$' -V
```

Linux x86-64 Release, player-images, без StyxRPC: **354 пройдены,
16 пропущены, 0 упали из 370** тестов SWF/AVM2/кодеков.
CI Bundled dependencies предыдущей v0.2496: сборки Ubuntu, macOS и Android
arm64 прошли, Windows MSVC остановился на GCC-специфичных атомарных
операциях `worker_c.c` (job 160264903849). Ошибка переносимости остаётся.
Проверка документации всё ещё находит ранее устаревшие ссылки вне этой
серии; несвязанные автоматические изменения не включены.

R03/R04 продолжаются: есть расширение знака, ещё нет domainMemory
load/store, Vector и их компиляторного lowering. Подсказки рендера
не означают аппаратного ускорения. Linux x86-64 JIT проверен локально;
другие архитектуры и эталоны версий Player ещё предстоит проверить.

## 0.2496 — R01/R02: исходная версия ABC-плана и регрессии

[Версия контейнера в плане](../src/avm2/initializer.hpp#L414) фиксируется
[парсером](../src/swf/parser.cpp#L117), переносится в [домен](../src/avm2/domain_resource.cpp#L99)
и сохраняется при [копировании worker](../src/avm2/worker_plans.cpp#L327).
Домен отклоняет неизвестную версию. Это основание для будущих версионных
ограничений классов и API; сами каталоги Player 10.0/10.1 пока не добавлены.
[Тест смешанных версий](../tests/avm2_container_versions.cpp) загружает SWF
9 и 10 в обоих порядках, сравнивает независимые планы после GC и проверяет
статистику JIT. [Тест worker](../tests/avm2_worker_values.cpp) проверяет
исходную версию непосредственно в исполняемом плане рабочего потока;
шесть вариантов в двух версиях и обоих движках, 24 запуска локального
transport. Проверки нативных входов без fallback сохранены.

Расширенная сборка Linux x86-64 Release, player-images, без StyxRPC:
**353 пройдены, 16 пропущены, 0 упали из 369** программ SWF/AVM2/кодеков.
Первый прогон выявил отсутствие правила skip для desktop toolbar без
внешнего SWF/шрифта и устаревшее ожидание запрета дочернего потока
(воспроизводится с библиотекой v0.2494). Тест теперь подтверждает
заглушение только root, доставку PCM дочернего потока и отклонение
повреждённого дочернего блока. Проверка IDE без fixture корректно
пропущена, не считается пройденной.

Команды после конфигурации player-images из R03:

```sh
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_avm2_container_versions flashvm_tests_avm2_worker_values \
  flashvm_tests_swf_muted_stream_import
ctest --test-dir build-r03 -R '^flashvm_tests_(avm2_|swf_|image_codecs_swf_)' -j8 --output-on-failure
```

Для широкого прогона сначала собрать все соответствующие тестовые цели
(или полный проект). 16 пропусков относятся к внешним SWF, инструментам
или отсутствующим возможностям хоста. Полная сборка всех проектов,
физические устройства, другие ABI, каталог API и R03 остаются открытыми.

## 0.2495 — первая часть R03: DefineBitsJPEG4

R01 и R02 остаются в работе; R03 начат. Общий [парсер](../src/swf/parser.cpp)
и [допуск тегов AVM2](../src/swf/avm2_profile.cpp) теперь допускают тег 90
для SWF 10, а [декодер](../src/swf/bitmap.cpp) проверяет восьмибайтовый
заголовок, смещение и единственный точный zlib-поток альфа-канала после
JPEG. Поддержаны встроенные PNG/GIF без отдельного потока альфа.
Ненулевой JPEG DeblockParam отклоняется как неподдерживаемый: сам фильтр
deblocking пока отсутствует. Для PNG/GIF поле не применяется.
AVM1-допуск и остальные новые теги не изменены.

[Новый тест JPEG4](../tests/image_codecs_swf_jpeg4.cpp) проверяет каждый
обрезанный префикс ресурса, версии, лимиты, JPEG/PNG/GIF, альфа-пиксели
текстурной фигуры, FWS/CWS, транзакционную загрузку и входы JIT без fallback.
Linux x86-64 с player-images: JPEG4, JPEG2/3 и PNG/GIF — 3/3 теста прошли.
Не проверены физические устройства, остальные ABI и ненулевой JPEG deblocking.

```sh
cmake -S flashVM -B build-r03 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r03 --parallel 8 --target \
  flashvm_tests_image_codecs_swf_jpeg4 flashvm_tests_image_codecs_swf_jpeg \
  flashvm_tests_image_codecs_swf_png_gif
ctest --test-dir build-r03 -R '^flashvm_tests_image_codecs_swf_(jpeg4|jpeg|png_gif)$' --output-on-failure
```

## 0.2494 — первый аудит и допуск версий

База: master 2fc97b47e8679bb49da50e1f94a81cd20dce3b7f.

| Серия | Статус | Доказательства / остаток |
| --- | --- | --- |
| R01 | В работе | Первая сборка Linux x86-64 Release с player-jit выявила устаревшие вызовы декодера фигур в тестах после добавления аргумента версии SWF. Передаётся исходная версия SWF 8, чтобы сохранить тесты зарезервированных битов. Полный baseline, другие ABI и физические устройства ещё требуют проверки. |
| R02 | В работе | SWF 10 с AVM2 допускает прежний проверяемый профиль ABC и тегов без обязательного флага winding в Shape4. Допуск AVM1 сохранён. Будущие версии контейнера отклоняются до распаковки. Версионные каталоги Player 10.0/10.1, ограничения API домена и межверсионные библиотеки остаются открытыми. |
| R03–R25 | Открыты | См. роадмап. Полная совместимость SWF 10, SWF 13, Stage3D и Player 13 не заявляется. |

[Парсер SWF](../src/swf/parser.cpp) разделяет допуск AVM1 и AVM2.
Проверка ABC и тегов сохраняется: одна смена номера заголовка не означает
поддержку новых возможностей. [Тест ABC](../tests/avm2_abc.cpp) проверяет
SWF 9 и 10 в FWS/CWS, отдельный фильм, замену, неверный ABC и лимит
инструкций. [Скалярный тест](../tests/avm2_scalar.cpp) проверяет по 86
значений trace для каждой версии, неверные методы, неподдерживаемые будущие
версии и статистику входов JIT. На Linux x86-64 он прошёл в интерпретаторе
и реальном машинном коде JIT без fallback.
[Тест AVM1](../tests/swf_movieclip_timeline.cpp) подтверждает сохранение
запрета обычного SWF 10 с AVM1.

Воспроизведение из корня репозитория (CMake и Ninja):

```sh
cmake -S flashVM -B build-r02 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-r02 --parallel 8 --target \
  flashvm_tests_avm2_scalar flashvm_tests_avm2_abc \
  flashvm_tests_swf_movieclip_timeline flashvm_tests_swf_bitmap_allocation \
  flashvm_tests_swf_shape4_errors
ctest --test-dir build-r02 -R '^flashvm_tests_(avm2_scalar|avm2_abc|swf_movieclip_timeline|swf_bitmap_allocation|swf_shape4_errors)$' --output-on-failure
```

Все пять выбранных тестов прошли. Дополнительно собраны и успешно
пройдены все 30 изменённых тестовых программ, включая четыре из
первого прогона (31 уникальная программа с учётом AVM1 timeline).
Обнаружены устаревшие якоря документации из предшествующих изменений;
не связанное с этой серией массовое обновление оставлено отдельной задачей. Эта headless-сборка не включает кодеки
изображений, медиа и шрифты; она не заменяет проверку физических устройств/GPU.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_abc_numeric` | function | [src/avm2/handlers.cpp:99](../src/avm2/handlers.cpp#L99) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `fvm_scene3d_clip_get_pose` | function | [include/flashvm/scene3d.h:134](../include/flashvm/scene3d.h#L134) |
| `fvm_scene3d_clip_relative_pose` | function | [include/flashvm/scene3d.h:362](../include/flashvm/scene3d.h#L362) |
| `fvm_scene3d_clip_set_pose` | function | [include/flashvm/scene3d.h:126](../include/flashvm/scene3d.h#L126) |
| `fvm_scene3d_clip_set_transform` | function | [include/flashvm/scene3d.h:166](../include/flashvm/scene3d.h#L166) |
| `fvm_scene3d_clip_world_pose` | function | [include/flashvm/scene3d.h:148](../include/flashvm/scene3d.h#L148) |
| `fvm_scene3d_compose` | function | [include/flashvm/scene3d.h:77](../include/flashvm/scene3d.h#L77) |
| `fvm_scene3d_from_affine` | function | [include/flashvm/scene3d.h:70](../include/flashvm/scene3d.h#L70) |
| `fvm_scene3d_project` | function | [include/flashvm/scene3d.h:99](../include/flashvm/scene3d.h#L99) |
| `fvm_scene3d_relative` | function | [include/flashvm/scene3d.h:87](../include/flashvm/scene3d.h#L87) |
| `fvm_scene3d_unproject` | function | [include/flashvm/scene3d.h:111](../include/flashvm/scene3d.h#L111) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
