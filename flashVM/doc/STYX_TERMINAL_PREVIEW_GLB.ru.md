# StyxTerminal.previewGLB

[StyxTerminal.previewModelGLB](STYX_TERMINAL_PREVIEW_MODEL_GLB.ru.md) открывает и статические сцены, и сетки с костями.

**0.3027 · R17.** [Открытие текстового STL через ModelIO](../../ide/tutorials/viewer-3d-stl.ru.md). Общая сетка CPU и GLES, текст остаётся доступен для копирования.

**0.3022 · R17.** Просмотрщик и значки используют нормали NORMAL после преобразования ModelIO, включая отражённые экземпляры. При отсутствии нормалей остаётся освещение грани. В [PLY](../../ide/tutorials/viewer-3d-ply.ru.md) поддержаны также индивидуальные цвета вершин. CPU и GLES интерполируют освещённый RGB с учётом перспективы. Одноцветная функция хоста [fvm_bitmap_set_model_glb](../include/flashvm/model_preview.h#L36) сохраняет прежнее освещение.

[Цветные модели PLY в IDE](../../ide/tutorials/viewer-3d-ply.ru.md)

[English](STYX_TERMINAL_PREVIEW_GLB.md) · [Практикум](../../ide/tutorials/viewer-3d.ru.md) · [ModelIO](../../common/modelio/doc/modelio_gltf_decode_scene_geometry.ru.md) · [Хост C](FVM_BITMAP_SET_MODEL_GLB.ru.md)

Парная IDE на AS3 загружает статическую бинарную сцену glTF 2.0 в сохранённую геометрию BitmapData. Установите согласованные модуль рабочего стола DisVM, фильм AS3 и плеер Styx с `FVM_BUILD_MODELIO=ON`. Запустите `./8.sh`, выберите **Файлы → Просмотр 3D → Открыть**. Выберите `planet.glb` из каталога моделей установки или создайте копию в рабочей папке командой `python3 ide/build_glb_example.py planet.glb` из корня репозитория. В строке состояния появится 1216 граней. Поверните модель мышью и дважды нажмите **Каркас**.

## Вызов из парного фильма

```as3
import flashvm.StyxTerminal;
var port:* = StyxTerminal;
var count:Number = port.previewGLB(surface, payload);
if (count > 0) {
    surface.drawModel3D([0, 0, 135, 298, 159]);
}
```

[Рендерер IDE](../../ide/as3/MeshViewRenderer.as3) заимствует доступный для записи BitmapData в `surface`. Строка `payload` содержит стандартное представление Base64 всего доверенного GLB без URL и префикса. [Служба DisVM](../../ide/dis/app/desktop-viewer-files.b) читает единый снимок через VFS. [Фоновый поток](../../ide/as3/WorkspaceFileJob.as3) отправляет команду B через существующий порт исходников. При успехе ответ содержит k и закодированные байты. Интерфейс отбрасывает устаревшие ответы и удаляет k до передачи модели владельцу фильма.

[Метод плеера](../src/styxrpc/player_terminal_avm2.cpp) доступен локальному корневому фильму связки в прежнем локальном режиме или при явном доверии хоста. Декодер работает синхронно без ввода-вывода. Он выбирает объявленную сцену по умолчанию, применяет преобразования, центрирует геометрию и вписывает её в единичную сферу. Для каждого примитива просмотрщик преобразует линейный RGB из `baseColorFactor` в sRGB перед освещением. Без материала он использует #55C6CB, с пустым материалом — белый. Миниатюра в общем диалоге использует те же цвета. Поддержаны встроенные треугольники. Внешние файлы, скелетная деформация, анимация, текстуры, прозрачность и физически корректное освещение пока не поддержаны. Используйте модели из доверенных источников.

При успехе возвращается положительное число треугольников, затем пример [рисует](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md) модель с заданной камерой. Сам импорт сохраняет пиксели. BitmapData владеет моделью до замены, освобождения через `setModel3D([], [])` или удаления. Копирование текста отключено для двоичных файлов. Ошибка данных, пустая сцена, неподдерживаемые возможности или отключённый декодер дают ноль без замены прежней сетки. Ошибка выделения памяти или исчерпание бюджета VM могут прервать вызов. Вызов хоста C сохраняет собственную семантику пустой сцены.

[Пределы](../../docs/LIMITS.ru.md) · [Генератор примера](../../ide/build_glb_example.py) · [Тест SDL с --glb](../../ide/tests/check_as3_file_dialog.py) · [Проверка CPU и EGL](../tests/model_preview_glb.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_bitmap_set_model_glb` | function | [include/flashvm/model_preview.h:36](../include/flashvm/model_preview.h#L36) |
<!-- source-links:end -->
